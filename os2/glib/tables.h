#ifndef MCOS2_TABLES_H
#define MCOS2_TABLES_H
typedef struct { const char *name; unsigned short uni[128]; } mcos2_codepage_t;
typedef struct { unsigned short start; unsigned char type; } mcos2_catrun_t;
typedef struct { unsigned short from, to; } mcos2_casepair_t;
extern const mcos2_codepage_t mcos2_codepages[];
extern const mcos2_catrun_t mcos2_catruns[];
extern const unsigned mcos2_ncatruns;
extern const mcos2_casepair_t mcos2_uppairs[], mcos2_lowpairs[];
extern const unsigned mcos2_ntoupper, mcos2_ntolower;
#endif
