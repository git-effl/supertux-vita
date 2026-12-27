#include <string.h>
#include <stddef.h>
#include <stdint.h>

unsigned int _newlib_heap_size_user = 216 * 1024 * 1024;
unsigned int sceUserMainThreadStackSize = 4 * 1024 * 1024;

void sceShaccCgExtEnableExtensions(void) {}
void sceShaccCgExtDisableExtensions(void) {}

// Compatibility shims for legacy OpenSSL symbols expected by libcurl.a
void *EVP_MD_CTX_create(void) { return NULL; }
void EVP_MD_CTX_destroy(void *ctx) { (void)ctx; }
void *UI_OpenSSL(void) { return NULL; }
long SSLeay(void) { return 0; }
void EVP_cleanup(void) {}
void ENGINE_cleanup(void) {}
void ERR_free_strings(void) {}
void CONF_modules_free(void) {}
void SSL_COMP_free_compression_methods(void) {}
void SSL_load_error_strings(void) {}
int SSL_library_init(void) { return 1; }
void OPENSSL_add_all_algorithms_noconf(void) {}
void *SSLv23_client_method(void) { return NULL; }

int sk_num(const void *st) { (void)st; return 0; }
void *sk_value(const void *st, int n) { (void)st; (void)n; return NULL; }
void sk_pop_free(const void *st, void (*func)(void *)) { (void)st; (void)func; }
void *sk_pop(const void *st) { (void)st; return NULL; }

/* Clean-room no-op stubs so unused GL/GXM backends are never linked */
#ifdef __cplusplus
extern "C" {
#endif
void *VITA_GXM_RenderDriver = 0;
int sceGxmInitialize(const void *p) { (void)p; return 0; }
int sceGxmTerminate(void) { return 0; }
int sceGxmCreateContext(const void *p, void **c) { (void)p; (void)c; return 0; }
int sceGxmDestroyContext(void *c) { (void)c; return 0; }
int sceGxmCreateRenderTarget(const void *p, void **r) { (void)p; (void)r; return 0; }
int sceGxmDestroyRenderTarget(void *r) { (void)r; return 0; }
int sceGxmColorSurfaceInit(void *s, int f, int t, int sc, int o, unsigned int w, unsigned int h, unsigned int st, void *d) { (void)s;(void)f;(void)t;(void)sc;(void)o;(void)w;(void)h;(void)st;(void)d; return 0; }
int sceGxmDepthStencilSurfaceInit(void *s, int f, int t, unsigned int st, void *d, void *st2) { (void)s;(void)f;(void)t;(void)st;(void)d;(void)st2; return 0; }
int sceGxmSyncObjectCreate(void **o) { (void)o; return 0; }
int sceGxmSyncObjectDestroy(void *o) { (void)o; return 0; }
int sceGxmShaderPatcherCreate(const void *p, void **sp) { (void)p; (void)sp; return 0; }
int sceGxmShaderPatcherDestroy(void *sp) { (void)sp; return 0; }
int sceGxmShaderPatcherRegisterProgram(void *sp, const void *p, void **id) { (void)sp; (void)p; (void)id; return 0; }
int sceGxmShaderPatcherUnregisterProgram(void *sp, void *id) { (void)sp; (void)id; return 0; }
int sceGxmShaderPatcherCreateVertexProgram(void *sp, void *id, const void *a, unsigned int ac, const void *s, unsigned int sc, void **vp) { (void)sp;(void)id;(void)a;(void)ac;(void)s;(void)sc;(void)vp; return 0; }
int sceGxmShaderPatcherReleaseVertexProgram(void *sp, void *vp) { (void)sp; (void)vp; return 0; }
int sceGxmShaderPatcherCreateFragmentProgram(void *sp, void *id, int f, int m, const void *b, const void *vp, void **fp) { (void)sp;(void)id;(void)f;(void)m;(void)b;(void)vp;(void)fp; return 0; }
int sceGxmShaderPatcherReleaseFragmentProgram(void *sp, void *fp) { (void)sp; (void)fp; return 0; }
int sceGxmProgramCheck(const void *p) { (void)p; return 0; }
int sceGxmBeginScene(void *c, unsigned int f, void *rt, const void *vr, void *so, void *cs, const void *ds, const void *dss) { (void)c;(void)f;(void)rt;(void)vr;(void)so;(void)cs;(void)ds;(void)dss; return 0; }
int sceGxmEndScene(void *c, const void *vh, const void *fh) { (void)c;(void)vh;(void)fh; return 0; }
void sceGxmSetVertexProgram(void *c, const void *vp) { (void)c;(void)vp; }
void sceGxmSetFragmentProgram(void *c, const void *fp) { (void)c;(void)fp; }
int sceGxmReserveVertexDefaultUniformBuffer(void *c, void **ub) { (void)c;(void)ub; return 0; }
int sceGxmReserveFragmentDefaultUniformBuffer(void *c, void **ub) { (void)c;(void)ub; return 0; }
int sceGxmSetUniformDataF(void *ub, const void *p, unsigned int co, unsigned int cc, const float *sd) { (void)ub;(void)p;(void)co;(void)cc;(void)sd; return 0; }
int sceGxmSetVertexStream(void *c, unsigned int si, const void *sd) { (void)c;(void)si;(void)sd; return 0; }
int sceGxmSetFragmentTexture(void *c, unsigned int ti, const void *t) { (void)c;(void)ti;(void)t; return 0; }
int sceGxmDraw(void *c, int pt, int ifmt, const void *id, unsigned int ic) { (void)c;(void)pt;(void)ifmt;(void)id;(void)ic; return 0; }
void sceGxmSetViewport(void *c, float xo, float xs, float yo, float ys, float zo, float zs) { (void)c;(void)xo;(void)xs;(void)yo;(void)ys;(void)zo;(void)zs; }
void sceGxmSetFrontPolygonMode(void *c, int m) { (void)c;(void)m; }
void sceGxmSetFrontStencilFunc(void *c, int f, int sf, int df, int dp, unsigned char cm, unsigned char wm) { (void)c;(void)f;(void)sf;(void)df;(void)dp;(void)cm;(void)wm; }
void sceGxmSetFrontStencilRef(void *c, unsigned char r) { (void)c;(void)r; }
int sceGxmSetYuvProfile(void *c, unsigned int i, int p) { (void)c;(void)i;(void)p; return 0; }
int sceGxmDisplayQueueAddEntry(void *os, void *ns, const void *cd) { (void)os;(void)ns;(void)cd; return 0; }
void sceGxmFinish(void *c) { (void)c; }

/* Extra stubs required by SDL_render_vita_gxm_tools.c.obj & SDL_render_vita_gxm_memory.c.obj */
void* sceGxmProgramFindParameterByName(const void* program, const char* name) { (void)program; (void)name; return NULL; }
uint32_t sceGxmProgramParameterGetResourceIndex(const void* param) { (void)param; return 0; }
int sceGxmDisplayQueueFinish(void) { return 0; }
void* sceGxmTextureGetData(const void* texture) { (void)texture; return NULL; }
int sceGxmTextureGetFormat(const void* texture) { (void)texture; return 0; }
int sceGxmTextureInitLinear(void* texture, const void* data, int texFormat, unsigned int width, unsigned int height, unsigned int mipCount) {
    (void)texture; (void)data; (void)texFormat; (void)width; (void)height; (void)mipCount; return 0;
}
int sceGxmTextureSetMinFilter(void* texture, int minFilter) { (void)texture; (void)minFilter; return 0; }
int sceGxmTextureSetMagFilter(void* texture, int magFilter) { (void)texture; (void)magFilter; return 0; }
int sceGxmMapMemory(void* base, size_t size, int attr) { (void)base; (void)size; (void)attr; return 0; }
int sceGxmUnmapMemory(void* base) { (void)base; return 0; }
int sceGxmMapVertexUsseMemory(void* base, size_t size, unsigned int* offset) { (void)base; (void)size; (void)offset; return 0; }
int sceGxmUnmapVertexUsseMemory(void* base) { (void)base; return 0; }
int sceGxmMapFragmentUsseMemory(void* base, size_t size, unsigned int* offset) { (void)base; (void)size; (void)offset; return 0; }
int sceGxmUnmapFragmentUsseMemory(void* base) { (void)base; return 0; }
#ifdef __cplusplus
}
#endif

int vglInitExtended(int a, int b, int c, int d, int e) { (void)a;(void)b;(void)c;(void)d;(void)e; return 0; }
void vglSwapBuffers(unsigned char a) { (void)a; }
void *vglGetProcAddress(const char *a) { (void)a; return 0; }
void glFinish(void) {}
void glClearColor(float r, float g, float b, float a) { (void)r;(void)g;(void)b;(void)a; }
void glClear(unsigned int m) { (void)m; }
unsigned int eglSwapInterval(void *d, int i) { (void)d;(void)i; return 1; }
