/* Types for the tables that tools/gen.py writes into rig.h. */
#ifndef MODEL_H
#define MODEL_H
enum { K_AC, K_LV12, K_LV24, K_USB, K_VIDEO, K_VGA, K_AUDIO, K_SPDIF, K_SPK, NKINDS };
typedef struct { const char *id; int amps; const char *what; } Circuit;
typedef struct {
    const char *id, *name, *model, *maker, *cat;
    float w, d, h; int watts; const char *src;
    float at[3]; int face; float sch[2];
    int color, ohms, va; const char *volts, *circuit, *controls, *note;
} Gear;
typedef struct { int kind; const char *from, *to; } FactoryWire;
typedef struct { const char *id, *kind; float box[6]; } Furniture;
typedef struct { const char *id, *name, *about; float w, d, h, shift[2]; const Furniture *furniture; } Venue;
typedef struct { const char *id, *name; int age; const char *build; float h, w, at[2]; unsigned color; const char *says[8]; } Person;
typedef struct { const char *id, *title; float at[2]; const char *gear, *did, *fix; } Mistake;
typedef struct { const char *id, *title, *did; } Gremlin;
typedef struct { const char *id, *about, *run[32]; } Script;
typedef struct { const char *phase; int min, split; const char *what, *why, *run[32], *verify; } Step;
typedef struct { const char *id, *about; } Look;
typedef struct { const char *part, *why; } Idea;
#define COUNT(a) ((int)(sizeof(a) / sizeof *(a)))
#endif
