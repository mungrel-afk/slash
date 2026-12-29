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

int get_tile_identifier_at(const TileMap& tile_map, int column_index, int row_index);
TileMap load_csv_map(const string& file_path, int tile_size_pixel);
void draw_tile_map(const TileMap& tile_map, Texture2D tileset_texture);
