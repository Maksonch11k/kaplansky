// Keep the C library's types and macros out of the C++ search engine.
#include "nausparse.h"
#include "schreier.h"
#if !HAVE_TLS
#error "Turbo workers require a thread-local build of nauty"
#endif

typedef void (*Action)(void *,const int *);
static TLS_ATTR Action action;
static TLS_ATTR void *payload;
static void generator(int count,int *perm,int *orbits,int num,int stab,int n)
{
    (void)count; (void)orbits; (void)num; (void)stab; (void)n;
    action(payload,perm);
}

int kap_label66(int n,size_t size,size_t *start,int *degree,int *edges,
                int *lab,int *ptn,int *orbits,int canonical,Action fn,void *arg)
{
    sparsegraph input={0},output={0};
    DEFAULTOPTIONS_SPARSEGRAPH(opt);
    statsblk stats;
    input.nv=n; input.nde=size;
    input.v=start; input.d=degree; input.e=edges;
    input.vlen=input.dlen=n; input.elen=size;
    opt.defaultptn=FALSE;
    opt.getcanon=canonical;
    opt.userautomproc=fn?generator:NULL;
    action=fn; payload=arg;
    sparsenauty(&input,lab,ptn,orbits,&opt,&stats,canonical?&output:NULL);
    action=NULL; payload=NULL;
    SG_FREE(output);
    return stats.errstatus;
}

void kap_free66(void)
{
    nausparse_freedyn(); nauty_freedyn(); nautil_freedyn();
    naugraph_freedyn(); schreier_freedyn();
}
