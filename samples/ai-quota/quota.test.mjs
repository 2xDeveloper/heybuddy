import test from 'node:test';
import assert from 'node:assert/strict';
import { reserve, finish, quota, limitFrom, DAY, LEASE, LIMIT } from './quota.mjs';
test('the per-phone limit, then denied, with server-time rolling expiry', () => {
  let e = [];
  const now = 100000000,
    limit = 5;
  for (let i = 0; i < 5; i++) {
    const r = reserve(e, String(i), now + i * 1000, limit);
    assert.ok(!r.error);
    e = finish(r.entries, String(i), true, now + i * 1000 + 100);
  }
  assert.equal(reserve(e, 'six', now + 6000, limit).error, 'daily_limit');
  assert.equal(quota(e, now + DAY + 99, limit).remaining, 0);
  assert.equal(quota(e, now + DAY + 100, limit).remaining, 1);
  assert.equal(quota(e, now + DAY + 5000, limit).remaining, 5);
});
test('limit comes from the deployment, with a safe default', () => {
  assert.equal(limitFrom({ DEVICE_DAILY_LIMIT: '250' }), 250);
  assert.equal(limitFrom({}), LIMIT);
  assert.equal(limitFrom({ DEVICE_DAILY_LIMIT: 'lots' }), LIMIT);
  assert.equal(limitFrom({ DEVICE_DAILY_LIMIT: '0' }), LIMIT);
});
test('failed requests refunded, two at once at most, duplicate IDs never spend twice', () => {
  let r = reserve([], 'a', 1000);
  r = reserve(r.entries, 'b', 1001);
  assert.ok(!r.error); // two at once is fine
  assert.equal(reserve(r.entries, 'c', 1002).error, 'busy'); // but not a third
  let e = finish(r.entries, 'a', false, 1003);
  e = finish(e, 'b', true, 1004);
  assert.equal(quota(e, 1004).remaining, LIMIT - 1);
  assert.equal(reserve(e, 'a', 1005).error, 'duplicate_request');
  assert.equal(reserve(e, 'b', 1006).error, 'duplicate_request');
});
test('abandoned reservation expires without using an answer; retries capped', () => {
  const r = reserve([], 'a', 1000);
  assert.equal(quota(r.entries, 1000 + LEASE).remaining, LIMIT);
  let e = [];
  const limit = 3;
  for (let i = 0; i < limit + 30; i++) {
    const x = reserve(e, String(i), 1000 + i, limit);
    e = finish(x.entries, String(i), false, 1000 + i);
  }
  assert.equal(reserve(e, 'extra', 5000, limit).error, 'retry_limit');
});
test('serialized concurrent reservations allow two outstanding requests', async () => {
  let e = [],
    chain = Promise.resolve();
  const reserveAtomic = (id) => {
    const result = chain.then(() => {
      const r = reserve(e, id, 1000);
      e = r.entries;
      return r;
    });
    chain = result;
    return result;
  };
  const results = await Promise.all(Array.from({ length: 20 }, (_, i) => reserveAtomic(String(i))));
  assert.equal(results.filter((r) => !r.error).length, 2);
});
