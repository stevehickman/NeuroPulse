import { describe, expect, it } from 'vitest';
import type { NPProtocolEntry } from '../../../../common/types/protocol';
import { familyRows } from './WarrantyOwner';

const entry = (id: string, name: string, familyId?: string): NPProtocolEntry =>
  ({ kind: 'single', protocol: { id, name, version: '1', ...(familyId ? { familyId } : {}) } }) as unknown as NPProtocolEntry;

describe('the helmet owner page lists families (REQ-NPPS-45)', () => {
  // @verifies REQ-NPPS-45#a
  it('groups versions into one row, by name, and marks the archived family not offered', () => {
    const b1 = entry('b1', 'Beta'), b2 = entry('b2', 'Beta', 'b1'), a1 = entry('a1', 'Alpha');
    const rows = familyRows([b1, b2, a1], (e) => e === a1);
    expect(rows.map((r) => [r.name, r.versions, r.offered])).toEqual([['Alpha', 1, false], ['Beta', 2, true]]);
  });
});
