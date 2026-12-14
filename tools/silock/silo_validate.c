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

static int read_object(DBfile *db, const char *name, DBObjectType k)
{
    int ok = 0;
    /* Generic TOC entries need a type inquiry before dispatch. */
    if (k == DB_USERDEF)
        k = (DBObjectType) DBInqVarType(db,name);

    switch(k) {
    case DB_CURVE: GET(DBcurve, DBGetCurve, DBFreeCurve); break;
    case DB_MULTIMESH: GET(DBmultimesh, DBGetMultimesh, DBFreeMultimesh); break;
    case DB_MULTIMESHADJ: {
        DBmultimeshadj *p = DBGetMultimeshadj(db,name,0,NULL);
        ok = p != NULL; if(p) DBFreeMultimeshadj(p); break;
    }
    case DB_MULTIVAR: GET(DBmultivar, DBGetMultivar, DBFreeMultivar); break;
    case DB_MULTIMAT: GET(DBmultimat, DBGetMultimat, DBFreeMultimat); break;
    case DB_MULTIMATSPECIES: GET(DBmultimatspecies, DBGetMultimatspecies, DBFreeMultimatspecies); break;
    case DB_CSGMESH: GET(DBcsgmesh, DBGetCsgmesh, DBFreeCsgmesh); break;
    case DB_CSGVAR: GET(DBcsgvar, DBGetCsgvar, DBFreeCsgvar); break;
    case DB_DEFVARS: GET(DBdefvars, DBGetDefvars, DBFreeDefvars); break;
    case DB_QUADRECT:
    case DB_QUADCURV:
    case DB_QUADMESH: GET(DBquadmesh, DBGetQuadmesh, DBFreeQuadmesh); break;
    case DB_QUADVAR: GET(DBquadvar, DBGetQuadvar, DBFreeQuadvar); break;
    case DB_UCDMESH: GET(DBucdmesh, DBGetUcdmesh, DBFreeUcdmesh); break;
    case DB_UCDVAR: GET(DBucdvar, DBGetUcdvar, DBFreeUcdvar); break;
    case DB_POINTMESH: GET(DBpointmesh, DBGetPointmesh, DBFreePointmesh); break;
    case DB_POINTVAR: GET(DBmeshvar, DBGetPointvar, DBFreePointvar); break;
    case DB_MATERIAL: GET(DBmaterial, DBGetMaterial, DBFreeMaterial); break;
    case DB_MATSPECIES: GET(DBmatspecies, DBGetMatspecies, DBFreeMatspecies); break;
    case DB_VARIABLE: GET(void, DBGetVar, free); break;
    case DB_FACELIST: GET(DBfacelist, DBGetFacelist, DBFreeFacelist); break;
    case DB_ZONELIST: GET(DBzonelist, DBGetZonelist, DBFreeZonelist); break;
    case DB_PHZONELIST: GET(DBphzonelist, DBGetPHZonelist, DBFreePHZonelist); break;
    case DB_CSGZONELIST: GET(DBcsgzonelist, DBGetCSGZonelist, DBFreeCSGZonelist); break;
    case DB_ARRAY: GET(DBcompoundarray, DBGetCompoundarray, DBFreeCompoundarray); break;
    case DB_MRGTREE: GET(DBmrgtree, DBGetMrgtree, DBFreeMrgtree); break;
    case DB_GROUPELMAP: GET(DBgroupelmap, DBGetGroupelmap, DBFreeGroupelmap); break;
    case DB_MRGVAR: GET(DBmrgvar, DBGetMrgvar, DBFreeMrgvar); break;
    default:
        fprintf(stderr, "No type-specific reader for %s (object type %d)\n",
            name, (int) k);
        break;
    }
    return ok;
}
#undef GET

struct entry { char *name; DBObjectType kind; int link; };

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
    X(curve,DB_CURVE) \
    X(multimesh,DB_MULTIMESH) \
    X(multimeshadj,DB_MULTIMESHADJ) \
    X(multivar,DB_MULTIVAR) \
    X(multimat,DB_MULTIMAT) \
    X(multimatspecies,DB_MULTIMATSPECIES) \
    X(csgmesh,DB_CSGMESH) \
    X(csgvar,DB_CSGVAR) \
    X(defvars,DB_DEFVARS) \
    X(qmesh,DB_QUADMESH) \
    X(qvar,DB_QUADVAR) \
    X(ucdmesh,DB_UCDMESH) \
    X(ucdvar,DB_UCDVAR) \
    X(ptmesh,DB_POINTMESH) \
    X(ptvar,DB_POINTVAR) \
    X(mat,DB_MATERIAL) \
    X(matspecies,DB_MATSPECIES) \
    X(var,DB_VARIABLE) \
    X(obj,DB_USERDEF) \
    X(array,DB_ARRAY) \
    X(mrgtree,DB_MRGTREE) \
    X(groupelmap,DB_GROUPELMAP) \
    X(mrgvar,DB_MRGVAR) \
    X(dir,DB_DIR)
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
        if(entries[j].kind == DB_DIR) {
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
