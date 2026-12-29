#include "maploader.h"
#include "raylib.h"
using namespace std;


int get_tile_identifier_at(const TileMap& tile_map, int column_index, int row_index)
{
    if (column_index < 0 || column_index >= tile_map.map_column_count || row_index < 0 ||
        row_index >= tile_map.map_row_count)
    {
        return -1;
    }

    int flat_index = row_index * tile_map.map_column_count + column_index;
    return tile_map.tile_identifiers[flat_index];
}

TileMap load_csv_map(const string& file_path, int tile_size_pixels)
{
    TileMap loaded_tile_map;
    loaded_tile_map.tile_size_pixels = tile_size_pixels;

    ifstream input_file_stream(file_path);

    if (!input_file_stream.is_open())
    {
        printf("Error: Could not open Tiled CSV file: %s\n", file_path.c_str());
        return loaded_tile_map;
    }

    string current_line_text;
    while (getline(input_file_stream, current_line_text))
    {
        if (!current_line_text.empty() && current_line_text.back() == '\r')
        {
            current_line_text.pop_back();
        }

        if (current_line_text.empty())
        {
            continue;
        }

        stringstream line_string_stream(current_line_text);
        string cell_text;
        int current_row_column_count = 0;

        while (getline(line_string_stream, cell_text, ','))
        {
            if (cell_text.empty())
            {
                continue;
            }

            long long raw_tile_value = stoll(cell_text);
            int clean_tile_identifier = -1;

            if (raw_tile_value >= 0)
            {
                // Strip Tiled's top 3 flip/rotation flag bits to recover the base tile ID
                clean_tile_identifier = static_cast<int>(raw_tile_value & 0x1FFFFFFF);
            }

            loaded_tile_map.tile_identifiers.push_back(clean_tile_identifier);
            current_row_column_count++;
        }

        if (current_row_column_count > 0)
        {
            if (loaded_tile_map.map_column_count == 0)
            {
                loaded_tile_map.map_column_count = current_row_column_count;
            }

            loaded_tile_map.map_row_count++;
        }
    }

    return loaded_tile_map;
}

void draw_tile_map(const TileMap& tile_map, Texture2D tileset_texture)
{
    if (tile_map.tile_size_pixels <= 0 || tileset_texture.width < tile_map.tile_size_pixels)
    {
        return;
    }

    int tileset_column_count = tileset_texture.width / tile_map.tile_size_pixels;

    for (int row_index = 0; row_index < tile_map.map_row_count; row_index++)
    {
        for (int column_index = 0; column_index < tile_map.map_column_count; column_index++)
        {
            int tile_identifier = get_tile_identifier_at(tile_map, column_index, row_index);

            if (tile_identifier < 0)
            {
                continue;
            }

            int tileset_column_index = tile_identifier % tileset_column_count;
            int tileset_row_index = tile_identifier / tileset_column_count;

            Rectangle source_rectangle;
            source_rectangle.x = static_cast<float>(tileset_column_index * tile_map.tile_size_pixels);
            source_rectangle.y = static_cast<float>(tileset_row_index * tile_map.tile_size_pixels);
            source_rectangle.width = static_cast<float>(tile_map.tile_size_pixels);
            source_rectangle.height = static_cast<float>(tile_map.tile_size_pixels);

            Vector2 world_position;
            world_position.x = static_cast<float>(column_index * tile_map.tile_size_pixels);
            world_position.y = static_cast<float>(row_index * tile_map.tile_size_pixels);

            DrawTextureRec(tileset_texture, source_rectangle, world_position, WHITE);
        }
    }
}
