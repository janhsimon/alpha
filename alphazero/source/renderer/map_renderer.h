#pragma once

struct AMPMap;

void load_map_renderer(const struct AMPMap* map);
void free_map_renderer();

void render_map();