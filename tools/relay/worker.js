// Kenshi Together - bug report relay (Cloudflare Worker).
//
// The game posts multipart/form-data: description (player's text), info (build + where), report (bug-report.zip) and, for a
// nearby player's logs joining an earlier report, thread_id. This worker forwards it to the Discord webhook kept in the
// secret DISCORD_WEBHOOK (never in the game, so the public DLL cannot leak it), and answers what the game expects:
//   "sent thread=<id>"  the Discord thread the report opened (forum channel), so a friend's logs join it
//   "sent"              posted, no thread (ordinary text channel)
//   503 + Retry-After   Discord asked to slow down (the game retries)
//   404                 the thread to join is gone (the game stops)
// POST /test checks the upload the same way and answers like the real path but posts NOTHING to Discord.

const MAX_BYTES = 9_500_000;   // the game keeps its zip under 8 MB; Discord webhooks accept 10 MB
const MIN_GAP_MS = 20_000;     // one report per IP per 20 s (per worker instance): a cheap brake on spam

const lastByIp = new Map();

function text(body, status = 200, extra = {}) {
  return new Response(body, { status, headers: { 'content-type': 'text/plain; charset=utf-8', ...extra } });
}

function clip(s, n) {
  s = String(s ?? '').replace(/@(everyone|here)/g, '@​$1');
  return s.length > n ? s.slice(0, n - 1) + '…' : s;
}

async function toDiscord(hook, { query, payload, file, filename }) {
  const fd = new FormData();
  fd.append('payload_json', JSON.stringify({ ...payload, allowed_mentions: { parse: [] } }));
  if (file) fd.append('files[0]', file, filename);
  return fetch(hook + (hook.includes('?') ? '&' : '?') + 'wait=true' + (query || ''), { method: 'POST', body: fd });
}

function retryAnswer(r) {
  const after = Math.min(60, Math.max(1, Math.ceil(Number(r.headers.get('retry-after') || 5))));
  return text('discord busy', 503, { 'retry-after': String(after) });
}

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    const isTest = url.pathname.replace(/\/+$/, '') === '/test';
    if (request.method !== 'POST') return text('Kenshi Together bug report relay', 200);

    const len = Number(request.headers.get('content-length') || 0);
    if (len > MAX_BYTES) return text('too large', 413);

    const ip = request.headers.get('cf-connecting-ip') || '?';
    const now = Date.now();
    let form;
    try { form = await request.formData(); } catch { return text('bad form', 400); }
    const description = form.get('description');
    const info = form.get('info');
    const report = form.get('report');
    const threadId = String(form.get('thread_id') || '').trim();
    if (typeof description !== 'string' || typeof info !== 'string' || !report || typeof report === 'string') return text('missing fields', 400);
    if (threadId && !/^\d{1,20}$/.test(threadId)) return text('bad thread', 400);
    if (report.size > MAX_BYTES) return text('too large', 413);

    if (isTest) {
      const ts = String(form.get('test_status') || '');
      if (ts === '503') return text('test busy', 503, { 'retry-after': '1' });
      if (ts === '404') return text('test thread gone', 404);
      return text(threadId ? `sent ${report.size}` : `sent thread=1 ${report.size}`);
    }

    if (!threadId) {   // a friend's logs joining a report are not braked: they come right after it
      const last = lastByIp.get(ip) || 0;
      if (now - last < MIN_GAP_MS) return text('slow down', 503, { 'retry-after': String(Math.ceil((MIN_GAP_MS - (now - last)) / 1000)) });
      lastByIp.set(ip, now);
    }

    const hook = env.DISCORD_WEBHOOK;
    if (!hook) return text('relay not configured', 500);

    if (threadId) {
      const r = await toDiscord(hook, {
        query: '&thread_id=' + threadId,
        payload: { content: clip('Logs from a nearby player\n`' + info + '`', 1900) },
        file: report, filename: 'nearby-player-logs.zip',
      });
      if (r.status === 429 || r.status >= 500) return retryAnswer(r);
      if (r.status === 404 || r.status === 400) return text('thread gone', 404);
      return r.ok ? text('sent') : text('discord refused ' + r.status, 502);
    }

    const title = clip(description.split(/\r?\n/)[0].trim() || 'Bug report', 90);
    const payload = {
      content: clip('**Bug report**\n' + description, 1800) + '\n`' + clip(info, 180) + '`',
    };
    // forum channel: the report opens its own thread; ordinary channel: Discord refuses thread_name, post plainly
    let inThread = true;
    let r = await toDiscord(hook, { payload: { ...payload, thread_name: title }, file: report, filename: 'bug-report.zip' });
    if (r.status === 400) { inThread = false; r = await toDiscord(hook, { payload, file: report, filename: 'bug-report.zip' }); }
    if (r.status === 429 || r.status >= 500) return retryAnswer(r);
    if (!r.ok) return text('discord refused ' + r.status, 502);
    const msg = await r.json().catch(() => ({}));
    // in a forum, the message's channel is the thread it opened
    return text(inThread && msg && /^\d+$/.test(String(msg.channel_id || '')) ? `sent thread=${msg.channel_id}` : 'sent');
  },
};
