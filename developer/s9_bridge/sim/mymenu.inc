int nm_my_add(nm_mymenu *m, u16 key)
{
    for (int k = 0; k < m->count; k++) if (m->key[k] == key) return -2;
    if (m->count >= NM_MY_MAX) return -1;
    m->key[m->count++] = key; return 0;
}
int nm_my_del(nm_mymenu *m, int pos) { if (pos < 0 || pos >= m->count) return -1; for (int k = pos; k + 1 < m->count; k++) m->key[k] = m->key[k + 1]; m->count--; return 0; }
void nm_my_clear(nm_mymenu *m) { m->count = 0; }
int nm_my_move(nm_mymenu *m, int from, int to)
{
    if (from < 0 || from >= m->count || to < 0 || to >= m->count) return -1;
    u16 k = m->key[from];
    if (from < to) for (int j = from; j < to; j++) m->key[j] = m->key[j + 1]; else for (int j = from; j > to; j--) m->key[j] = m->key[j - 1];
    m->key[to] = k; return 0;
}
