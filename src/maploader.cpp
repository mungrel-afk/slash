#include "maploader.h"
#include "raylib.h"
#include <string>
using namespace std;

int ObtainTileIndex(const TileMap& tile_map, int column_index, int row_index)
{
    // Checks if the given indices are valid or empty. Tiled shows empty tiles as -1.
    if (column_index < 0 || column_index >= tile_map.map_column_count || row_index < 0 ||
        row_index >= tile_map.map_row_count)
    {
        return -1;
    }

    // Since the map is stored as a 1D array then we can retrieve the 2D array values by using some basic maths to
    // convert them. We then return the result.
    int flat_index = row_index * tile_map.map_column_count + column_index;
    return tile_map.tile_identifiers[flat_index];
}

TileMap LoadCSVMap(const string& file_path, int tile_size_pixels)
{
    TileMap loading_map;
    loading_map.tile_size_pixels = tile_size_pixels;
    // load in the file
    ifstream input_file_stream(file_path);

    if (!input_file_stream.is_open())
    {
        printf("Error: Unable to load file");
        return loading_map;
    }

    // Seperates each line in the CSV file into a row of ints
    string row_line;

    while (getline(input_file_stream, row_line))
    {
        if (row_line.empty() && row_line.back() == '\r') row_line.pop_back();
        if (row_line.empty()) continue;

        // Next we have to get each individual char in the row and seperate them by the comma delimiter
        stringstream row_cells(row_line);
        string cell;
        int current_col_count = 0;

        while (getline(row_cells, cell, ','))
        {

            if (cell.empty()) continue;

            // When exporting rotated elements in Tiled the value can exceed the int max and lead to integer overflow.
            // To account for this we store the raw value in a long long then recover it with a bit flip
            long long raw_tile_value = stoll(cell);
            int clean_tile_identifier = -1;
            if (raw_tile_value >= 0)
            {
                clean_tile_identifier = static_cast<int>(raw_tile_value & 0x1FFFFFFF);
            }
            loading_map.tile_identifiers.push_back(clean_tile_identifier);
            current_col_count++;
        }

        if (current_col_count > 0)
        {
            if (loading_map.map_column_count == 0)
            {
                loading_map.map_column_count = current_col_count;
            }

            loading_map.map_row_count++;
        }
    }
    return loading_map;
}

void DrawTileMap(const TileMap& tile_map, Texture2D tileset_texture)
{
    int tileset_col_count = tileset_texture.width / tile_map.tile_size_pixels;

    for (int col = 0; col < tile_map.map_column_count; col++)
    {
        for (int row = 0; row < tile_map.map_row_count; row++)
        {
            int tile_index = ObtainTileIndex(tile_map, col, row);
            if (tile_index < 0) continue;

            int tileset_col_index = tile_index % tileset_col_count;
            int tileset_row_index = tile_index / tileset_col_count;

            Rectangle source_rectangle;
            source_rectangle.x = static_cast<float>(tileset_col_index * tile_map.tile_size_pixels);
            source_rectangle.y = static_cast<float>(tileset_row_index * tile_map.tile_size_pixels);
            source_rectangle.width = static_cast<float>(tile_map.tile_size_pixels);
            source_rectangle.height = static_cast<float>(tile_map.tile_size_pixels);

            Vector2 world_position;
            world_position.x = static_cast<float>(col * tile_map.tile_size_pixels);
            world_position.y = static_cast<float>(row * tile_map.tile_size_pixels);

            DrawTextureRec(tileset_texture, source_rectangle, world_position, WHITE);
        }
    }
}
