#ifndef DD2_ASSETS_H
#define DD2_ASSETS_H
#include <stddef.h>
typedef struct AssetEntry { const char *name; const unsigned char *data; size_t size; } AssetEntry;
extern const AssetEntry g_assets[];
extern const size_t g_asset_count;
#endif
