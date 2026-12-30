#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include "raylib.h"
using namespace std;

struct TileMap
{
    vector<int> tile_identifiers;
    int map_column_count = 0;
    int map_row_count = 0;
    int tile_size_pixels = 32;
};

int ObtainTileIndex(const TileMap& tile_map, int column_index, int row_index);
TileMap LoadCSVMap(const string& file_path, int tile_size_pixel);
void DrawTileMap(const TileMap& tile_map, Texture2D tileset_texture);
