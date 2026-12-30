export const DAY = 86400000;
// AI requests per phone in a rolling 24 hours. Set for each deployment with DEVICE_DAILY_LIMIT.
export const LIMIT = 100;
// A request that never reports back stops counting as running after this long.
export const LEASE = 180000;
// Two requests at once per phone, not more.
export const PARALLEL = 2;

export function limitFrom(env) {
  const n = Number(env?.DEVICE_DAILY_LIMIT);
  return Number.isSafeInteger(n) && n >= 1 && n <= 5000 ? n : LIMIT;
}

// The caller runs read, change and write inside one Durable Object storage transaction.
export function clean(entries, now) {
  return entries
    .filter((e) => e.at > now - DAY)
    .map((e) => (e.state === 'pending' && e.at + LEASE <= now ? { ...e, state: 'failed' } : e));
}

export function quota(entries, now, limit = LIMIT) {
  const active = clean(entries, now).filter((e) => e.state === 'done' || e.state === 'pending');
  return {
    limit,
    remaining: Math.max(0, limit - active.length),
    resetAt: active.length ? Math.min(...active.map((e) => e.at)) + DAY : null,
    serverTime: now,
  };
}

export function reserve(entries, id, now, limit = LIMIT, parallel = PARALLEL) {
  entries = clean(entries, now);
  const status = quota(entries, now, limit);
  if (entries.some((e) => e.id === id)) return { entries, error: 'duplicate_request', status };
  if (status.remaining === 0) return { entries, error: 'daily_limit', status };
  if (entries.filter((e) => e.state === 'pending').length >= parallel)
    return { entries, error: 'busy', status };
  // Failed requests don't use the allowance, but can't be spammed endlessly either.
  if (entries.length >= limit + 30) return { entries, error: 'retry_limit', status };
  entries.push({ id, at: now, state: 'pending' });
  return { entries, status: quota(entries, now, limit) };
}

export function finish(entries, id, success, now) {
  entries = clean(entries, now);
  const entry = entries.find((e) => e.id === id && e.state === 'pending');
  if (!entry) throw new Error('reservation_expired');
  entry.state = success ? 'done' : 'failed';
  if (success) entry.at = now;
  return entries;
}
