/* PC-only virtual SD. No camera access, no writes to the real card. */
#include <assert.h>
#undef assert
#define assert(c) do { if (!(c)) { fprintf(stderr,"FAIL %s:%d %s\n", __FILE__, __LINE__, #c); fflush(stderr); exit(1); } } while (0)
static char files[2][NOVA_SCRATCH];
static int sizes[2], writes, fail_write, corrupt_read;
static const char *names[] = {"TEST17.CUB", "TEST33.CUB", "LARGE.CUB", "BAD.CUB", "TEALORNG.CUB"};
static int which(const char *p) {
    return !strcmp(p,"a:\\NOVA.CFG") ? 0 : !strcmp(p,"a:\\NOVA.NEW") ? 1 : -1;
}
int p_file_read(const char *p, void *d, u32 m) { return -1; }
int p_file_remove(const char *p) { return -1; }
int p_file_write(const char *p, const void *s, u32 n) {
    int k = which(p);
    assert(k >= 0 && n < NOVA_SCRATCH);
    writes++;
    if (fail_write) return -1;
    memcpy(files[k], s, n);
    files[k][n] = 0;
    sizes[k] = n;
    return n;
}
int p_fopen(const char *p) {
    assert(!strm);
    if (strstr(p,"NOVALUTS")) {
        strm = fopen(getenv("NOVA_TEST_LUT_PACK"), "rb");
        return strm ? 0 : -1;
    }
    if (strstr(p,"TEALORNG.CUB")) {
        strm = fopen(getenv("NOVA_TEST_SAMPLE_LUT"), "rb");
        return strm ? 0 : -1;
    }
    int k = which(p);
    if (k >= 0 && sizes[k]) {
        strm = fopen("test_card.tmp","w+b");
        assert(strm);
        fwrite(files[k],1,sizes[k],strm);
        if (corrupt_read) { rewind(strm); fputc('!',strm); }
        rewind(strm);
        return 0;
    }
    for (int i = 0; i < 4; i++) if (strstr(p, names[i])) {
        int n = i == 0 ? 17 : i == 1 ? 33 : i == 2 ? 65 : 2;
        strm = fopen("test_card.tmp","w+b");
        assert(strm);
        fprintf(strm,"LUT_3D_SIZE %d\n",n);
        if (i < 2) {
            for (int b=0;b<n;b++) for (int g=0;g<n;g++) for (int r=0;r<n;r++)
                fprintf(strm,"%.7f %.7f %.7f\n",r/(n-1.),g/(n-1.),b/(n-1.));
        } else fputs("0 0 0\n",strm);
        rewind(strm);
        return 0;
    }
    return -1;
}
int fs_get_volume(int d, void **v) { *v=files; return 0; }
int fs_find(void *v, void *s, int *h, void *a, int *f, unsigned l, int *h2) {
    if (!a) return -1;  /* exercise the array fallback of the original scanner */
    memset(a,0,5*128);
    for (int i=0;i<5;i++) strcpy((char *)a+i*128,names[i]);
    *f=5;
    return 0;
}
int fs_find_close(int h, int h2) { return 0; }
