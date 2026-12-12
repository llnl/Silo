/* Read every object exposed by the Silo TOC. */
#include <silo.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned long errors, passed, failed, skipped;
static void on_error(char *msg)
{
    ++errors;
    fprintf(stderr, "  Silo: %s\n", msg);
}

static void *allocate(size_t n)
{
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "Out of memory\n"); exit(2); }
    return p;
}

static char *copy_string(const char *s)
{
    char *p = allocate(strlen(s)+1);
    strcpy(p,s);
    return p;
}

static char *join(const char *dir, const char *name)
{
    char *p = allocate(strlen(dir)+strlen(name)+2);
    sprintf(p, "%s%s%s", dir, !strcmp(dir,"/") ? "" : "/", name);
    return p;
}

#define GET(T, G, F) do { T *p = G(db,name); ok = p != NULL; if(p) F(p); } while(0)

enum kind { K_curve, K_multimesh, K_multimeshadj, K_multivar, K_multimat, K_multimatspecies, K_csgmesh, K_csgvar, K_defvars, K_qmesh, K_qvar, K_ucdmesh, K_ucdvar, K_ptmesh, K_ptvar, K_mat, K_matspecies, K_var, K_obj, K_array, K_mrgtree, K_groupelmap, K_mrgvar, K_dir };

static int read_object(DBfile *db, const char *name, enum kind k)
{
    int ok = 0;
    switch(k) {
    case K_curve: GET(DBcurve, DBGetCurve, DBFreeCurve); break;
    case K_multimesh: GET(DBmultimesh, DBGetMultimesh, DBFreeMultimesh); break;
    case K_multimeshadj: {
        DBmultimeshadj *p = DBGetMultimeshadj(db,name,0,NULL);
        ok = p != NULL; if(p) DBFreeMultimeshadj(p); break;
    }
    case K_multivar: GET(DBmultivar, DBGetMultivar, DBFreeMultivar); break;
    case K_multimat: GET(DBmultimat, DBGetMultimat, DBFreeMultimat); break;
    case K_multimatspecies: GET(DBmultimatspecies, DBGetMultimatspecies, DBFreeMultimatspecies); break;
    case K_csgmesh: GET(DBcsgmesh, DBGetCsgmesh, DBFreeCsgmesh); break;
    case K_csgvar: GET(DBcsgvar, DBGetCsgvar, DBFreeCsgvar); break;
    case K_defvars: GET(DBdefvars, DBGetDefvars, DBFreeDefvars); break;
    case K_qmesh: GET(DBquadmesh, DBGetQuadmesh, DBFreeQuadmesh); break;
    case K_qvar: GET(DBquadvar, DBGetQuadvar, DBFreeQuadvar); break;
    case K_ucdmesh: GET(DBucdmesh, DBGetUcdmesh, DBFreeUcdmesh); break;
    case K_ucdvar: GET(DBucdvar, DBGetUcdvar, DBFreeUcdvar); break;
    case K_ptmesh: GET(DBpointmesh, DBGetPointmesh, DBFreePointmesh); break;
    case K_ptvar: GET(DBmeshvar, DBGetPointvar, DBFreePointvar); break;
    case K_mat: GET(DBmaterial, DBGetMaterial, DBFreeMaterial); break;
    case K_matspecies: GET(DBmatspecies, DBGetMatspecies, DBFreeMatspecies); break;
    case K_var: GET(void, DBGetVar, free); break;
    case K_obj:
        switch(DBInqVarType(db,name)) {
        case DB_FACELIST: GET(DBfacelist, DBGetFacelist, DBFreeFacelist); break;
        case DB_ZONELIST: GET(DBzonelist, DBGetZonelist, DBFreeZonelist); break;
        case DB_PHZONELIST: GET(DBphzonelist, DBGetPHZonelist, DBFreePHZonelist); break;
        case DB_CSGZONELIST: GET(DBcsgzonelist, DBGetCSGZonelist, DBFreeCSGZonelist); break;
        case DB_INVALID_OBJECT: break;
        default: GET(DBobject, DBGetObject, DBFreeObject); break;
        }
        break;
    case K_array: GET(DBcompoundarray, DBGetCompoundarray, DBFreeCompoundarray); break;
    case K_mrgtree: GET(DBmrgtree, DBGetMrgtree, DBFreeMrgtree); break;
    case K_groupelmap: GET(DBgroupelmap, DBGetGroupelmap, DBFreeGroupelmap); break;
    case K_mrgvar: GET(DBmrgvar, DBGetMrgvar, DBFreeMrgvar); break;
    case K_dir: break;
    }
    return ok;
}
#undef GET

struct entry { char *name; enum kind kind; int link; };

static void walk(DBfile *db, const char *dir)
{
    DBtoc *toc;
    struct entry *entries;
    size_t n = 0, j;
    int i, q;
    unsigned long before = errors;
    if (DBSetDir(db,dir)<0 || errors != before) {
        fprintf(stderr,"FAIL directory %s\n",dir); ++failed; return;
    }
    before = errors;
    toc = DBGetToc(db);
    if (!toc || errors != before) {
        fprintf(stderr,"FAIL TOC %s\n",dir); ++failed; return;
    }
#define C(field,K) n += toc->n##field;
#define FIELDS(X) \
    X(curve,K_curve) \
    X(multimesh,K_multimesh) \
    X(multimeshadj,K_multimeshadj) \
    X(multivar,K_multivar) \
    X(multimat,K_multimat) \
    X(multimatspecies,K_multimatspecies) \
    X(csgmesh,K_csgmesh) \
    X(csgvar,K_csgvar) \
    X(defvars,K_defvars) \
    X(qmesh,K_qmesh) \
    X(qvar,K_qvar) \
    X(ucdmesh,K_ucdmesh) \
    X(ucdvar,K_ucdvar) \
    X(ptmesh,K_ptmesh) \
    X(ptvar,K_ptvar) \
    X(mat,K_mat) \
    X(matspecies,K_matspecies) \
    X(var,K_var) \
    X(obj,K_obj) \
    X(array,K_array) \
    X(mrgtree,K_mrgtree) \
    X(groupelmap,K_groupelmap) \
    X(mrgvar,K_mrgvar) \
    X(dir,K_dir)
    FIELDS(C)
#undef C
    entries = allocate(n*sizeof(*entries));
    j = 0;
    /* Snapshot all names before any further Silo calls. */
#define C(field,K) \
    for(i=0;i<toc->n##field;++i) { \
        entries[j].name = copy_string(toc->field##_names[i]); \
        entries[j].kind = K; entries[j].link = 0; \
        for(q=0;q<toc->nsymlink;++q) \
            if(!strcmp(entries[j].name,toc->symlink_names[q])) entries[j].link=1; \
        ++j; \
    }
    FIELDS(C)
#undef C
#undef FIELDS
    for(j=0;j<n;++j) {
        char *path = join(dir,entries[j].name);
        if(entries[j].kind == K_dir) {
            if(entries[j].link || !strcmp(entries[j].name,".") || !strcmp(entries[j].name,"..")) {
                printf("SKIP directory link %s\n",path); ++skipped;
            } else walk(db,path);
        } else {
            int ok;
            printf("READ %s\n",path); fflush(stdout);
            before = errors;
            ok = DBSetDir(db,dir)>=0 && errors==before;
            if(ok) ok = read_object(db,entries[j].name,entries[j].kind);
            if(!ok || errors!=before) { fprintf(stderr,"FAIL %s\n",path); ++failed; }
            else ++passed;
        }
        free(path); free(entries[j].name);
    }
    free(entries);
}

int main(int argc, char **argv)
{
    DBfile *db;
    unsigned long before;
    if(argc!=2) { fprintf(stderr,"Usage: %s file.silo\n",argv[0]); return 2; }
    DBShowErrors(DB_ALL_AND_DRVR,on_error);
    DBSetDataReadMask2(DBAll);
    db = DBOpen(argv[1],DB_UNKNOWN,DB_READ);
    if(!db) return 2;
    if(errors) ++failed;
    walk(db,"/");
    before = errors;
    if(DBClose(db)<0 || errors!=before) ++failed;
    printf("Passed: %lu  Failed: %lu  Skipped: %lu  Error callbacks: %lu\n",passed,failed,skipped,errors);
    return failed ? 1 : 0;
}
