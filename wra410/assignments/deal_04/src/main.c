#define SDL_MAIN_USE_CALLBACKS 1 /* use the callbacks instead of main() */
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <emscripten.h>

// SDL base
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Texture *img = NULL;

#define WINDOW_WIDTH 48U
#define WINDOW_HEIGHT 48U

// pixel handling
struct drawn_pixel
{
    int x;
    int y;
    int color;
    int filled;
};

#define DRAWING_GRID_WIDTH 32
#define DRAWING_GRID_HEIGHT 32
#define DRAWING_GRID_X 12
#define DRAWING_GRID_Y 12

struct drawn_pixel pixel_buffer[DRAWING_GRID_WIDTH][DRAWING_GRID_HEIGHT];

void add_pixel(int x, int y, int color, bool filled)
{
    pixel_buffer[x][y].x = x;
    pixel_buffer[x][y].y = y;
    pixel_buffer[x][y].color = color;
    pixel_buffer[x][y].filled = filled;
};

SDL_Color hex_to_rgb(int hex)
{
    SDL_Color rgb_color;
    rgb_color.r = ((hex >> 16) & 0xFF); // Extract the RR byte
    rgb_color.g = ((hex >> 8) & 0xFF);  // Extract the GG byte
    rgb_color.b = ((hex) & 0xFF);       // Extract the BB byte
    rgb_color.a = 255;
    return rgb_color;
};

// palette creation
#define PALETTE_WIDTH 8
#define PALETTE_HEIGHT 32
#define PALETTE_X 2
#define PALETTE_Y 14

enum palette_type
{
    XTERM,
    GREYSCALE,
    RGB_CUBE,
    NUMBER_OF_PALETTE_TYPES
};
const char *palette_types[NUMBER_OF_PALETTE_TYPES] = {"XTERM", "GREYSCALE", "RGB_CUBE"};

int palette_selection = XTERM;

int prev_palette;

int selected_color = 0x000000;

bool keydown_state = false;

static const int xterm16_standard[PALETTE_WIDTH] = {
    0x000000, 0x800000, 0x008000, 0x808000,
    0x000080, 0x800080, 0x008080, 0xc0c0c0};
static const int xterm16_bright[PALETTE_WIDTH] = {
    0x808080, 0xff0000, 0x00ff00, 0xffff00,
    0x0000ff, 0xff00ff, 0x00ffff, 0xffffff};

static int color_matrix[PALETTE_HEIGHT][PALETTE_WIDTH];

void generate_palette(int palette_selection)
{
    int i;
    int j;
    if (palette_selection == XTERM)
    {

        for (i = 0; i < PALETTE_HEIGHT; i++)
        {
            int xterm_height_index = floor(i / 4);
            for (j = 0; j < PALETTE_WIDTH; j++)
            {
                if (j < PALETTE_WIDTH / 2)
                {
                    color_matrix[i][j] = xterm16_standard[xterm_height_index];
                }
                else
                {
                    color_matrix[i][j] = xterm16_bright[xterm_height_index];
                }
            }
        }
    }
    else if (palette_selection == GREYSCALE)
    {
        for (i = 0; i < PALETTE_HEIGHT; i++)
        {
            // only 80% sure this math is correct, either way it still creates a gradient
            int val = (i == 0) ? 0 : (255 * (((float)i + 1) / PALETTE_HEIGHT));
            for (j = 0; j < PALETTE_WIDTH; j++)
            {
                color_matrix[i][j] = ((val & 0xff) << 16) + ((val & 0xff) << 8) + (val & 0xff);
            }
        }
    }
    else if (palette_selection == RGB_CUBE)
    {
        // 3-3-2 bit RGB (8x8x4 palette)
        for (i = 0; i < PALETTE_HEIGHT; i++)
        {
            for (j = 0; j < PALETTE_WIDTH; j++)
            {
                float r_val_raw = ((float)i / 4.0f) * (255.0f / 7.75f);
                float g_val_raw = ((float)j) * (255.0f / 7.0f);
                float b_val_raw = (float)(i % 4) * (float)(255.0f / 3.0f);
                int r_val = round(r_val_raw);
                int g_val = round(g_val_raw);
                int b_val = round(b_val_raw);
                color_matrix[i][j] = ((r_val & 0xff) << 16) + ((g_val & 0xff) << 8) + (b_val & 0xff);
            }
        }
    };
    printf("Color Palette:\n");
    for (i = 0; i < PALETTE_HEIGHT; i++)
    {
        printf("%02d {", i);
        for (j = 0; j < PALETTE_WIDTH; j++)
        {
            if (j != (PALETTE_WIDTH - 1))
            {
                printf("%06X, ", color_matrix[i][j]);
            }
            else
            {
                printf("%06X", color_matrix[i][j]);
            };
        };
        printf("}\n");
    };
};

// defines regions of UI
struct region
{
    int x;
    int y;
    int w;
    int h;
};

// determines if point is in defined region
int point_in_region(int x, int y, struct region region)
{
    int x1 = region.x;
    int y1 = region.y;
    int x2 = (x1 + region.w) - 1;
    int y2 = (y1 + region.h) - 1;
    return x >= x1 && x <= x2 && y >= y1 && y <= y2;
};

// helper functions
void SDL_SetRenderDrawColorHex(SDL_Renderer *renderer, int hex)
{
    SDL_Color color = hex_to_rgb(hex);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
};

// clang-format off
// @ts-ignore
EM_JS(void, download_png, (const unsigned char *data, int size), {
    const bytes = HEAPU8.slice(data, data + size);

    const blob = new Blob([bytes],
                          {
                              type:
                                  'image/png'
                          });

    const url = URL.createObjectURL(blob);

    const link = document.createElement('a');
    link.href = url;
    link.download = 'sprite.png';

    document.body.appendChild(link);
    link.click();
    document.body.removeChild(link);

    setTimeout(() => URL.revokeObjectURL(url), 1000);
});
// clang-format on

int cursor_coords[2];

void get_cursor_coords()
{
    // get cursor relative position (grid pos)
    float cursor_x;
    float cursor_y;
    SDL_GetMouseState(&cursor_x, &cursor_y);
    int window_w;
    int window_h;
    SDL_GetWindowSize(window, &window_w, &window_h);
    int cursor_rel_x = floor((cursor_x / window_w) * WINDOW_WIDTH);
    int cursor_rel_y = floor((cursor_y / window_h) * WINDOW_HEIGHT);
    cursor_coords[0] = cursor_rel_x;
    cursor_coords[1] = cursor_rel_y;
}

int selected_color_coords[2];

void get_selected_color_coords()
{
    int i;
    int j;

    for (i = 0; i < PALETTE_HEIGHT; i++)
    {
        for (j = 0; j < PALETTE_WIDTH; j++)
        {
            if (color_matrix[i][j] == selected_color)
            {
                selected_color_coords[0] = j + PALETTE_X;
                selected_color_coords[1] = i + PALETTE_Y;
                break;
            }
        }
    }
}

// init
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    SDL_SetAppMetadata("Pixlr | Pixel Art Maker", "1.0", "");

    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!SDL_CreateWindowAndRenderer("Pixlr | Pixel Art Maker", WINDOW_WIDTH, WINDOW_HEIGHT, SDL_WINDOW_EXTERNAL, &window, &renderer))
    {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if (!SDL_SetRenderVSync(renderer, 1))
    {
        SDL_Log("Couldn't enable VSync: %s", SDL_GetError());
    }
    SDL_SetRenderLogicalPresentation(renderer, WINDOW_WIDTH, WINDOW_HEIGHT, SDL_LOGICAL_PRESENTATION_LETTERBOX);

    img = SDL_LoadTexture(renderer, "./assets/base.3.png");

    if (img == NULL)
    {
        SDL_Log("Failed to load texture: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetTextureScaleMode(img, SDL_SCALEMODE_PIXELART);

    generate_palette(XTERM);

    return SDL_APP_CONTINUE;
}

// Event handling
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if (event->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN)
    {
        keydown_state = true;

        get_cursor_coords();
        int cursor_rel_x = cursor_coords[0];
        int cursor_rel_y = cursor_coords[1];

        // palette region
        struct region palette_region = {PALETTE_X, PALETTE_Y, PALETTE_WIDTH, PALETTE_HEIGHT};
        if (point_in_region(cursor_rel_x, cursor_rel_y, palette_region))
        {
            int palette_select_x = cursor_rel_x - palette_region.x;
            int palette_select_y = cursor_rel_y - palette_region.y;
            selected_color = color_matrix[palette_select_y][palette_select_x];
            printf("Palette x: %d; Palette y: %d\n", palette_select_x, palette_select_y);
            printf("Selected Color: %06X\n", selected_color);
        };

        // clear region ('x' button)
        struct region clear_region = {41, 7, 5, 5};
        if (point_in_region(cursor_rel_x, cursor_rel_y, clear_region))
        {
            memset(pixel_buffer, 0, sizeof(pixel_buffer));
        };

        // download region ('o' button)
        struct region download_region = {35, 7, 5, 5};
        if (point_in_region(cursor_rel_x, cursor_rel_y, download_region))
        {
            SDL_Surface *surface;
            surface = SDL_CreateSurface(DRAWING_GRID_WIDTH, DRAWING_GRID_HEIGHT, SDL_PIXELFORMAT_RGBA32);
            SDL_ClearSurface(surface, 255, 255, 255, 255);
            int i;
            int j;
            for (i = 0; i < DRAWING_GRID_HEIGHT; i++)
            {
                for (j = 0; j < DRAWING_GRID_WIDTH; j++)
                {
                    if (pixel_buffer[j][i].filled)
                    {
                        SDL_WriteSurfacePixel(
                            surface,
                            pixel_buffer[j][i].x,
                            pixel_buffer[j][i].y,
                            hex_to_rgb(pixel_buffer[j][i].color).r,
                            hex_to_rgb(pixel_buffer[j][i].color).g,
                            hex_to_rgb(pixel_buffer[j][i].color).b,
                            255);
                    }
                }
            }
            if (!SDL_SavePNG(surface, "/sprite.png"))
            {
                SDL_Log("PNG export failed: %s", SDL_GetError());
            }

            FILE *file = fopen("/sprite.png", "rb");

            if (file)
            {
                fseek(file, 0, SEEK_END);
                long size = ftell(file);
                rewind(file);

                unsigned char *buffer = malloc(size);

                if (buffer)
                {
                    fread(buffer, 1, size, file);
                    download_png(buffer, size);
                    free(buffer);
                }

                fclose(file);
            }
            SDL_DestroySurface(surface);
        };

        // palette selection region
        struct region palette_selection_region = {PALETTE_X + 2, PALETTE_Y - 3, NUMBER_OF_PALETTE_TYPES * 2, 2};
        if (point_in_region(cursor_rel_x, cursor_rel_y, palette_selection_region))
        {
            int palette_selection_select_x = cursor_rel_x - palette_selection_region.x;
            palette_selection = palette_selection_select_x / 2;
            printf("Palette Selection: %s\n", palette_types[palette_selection]);
        };

        return SDL_APP_CONTINUE;
    }
    if (event->type == SDL_EVENT_MOUSE_BUTTON_UP)
    {
        keydown_state = false;
        return SDL_APP_CONTINUE;
    }
    return SDL_APP_CONTINUE;
}

// frame refresh loop
SDL_AppResult SDL_AppIterate(void *appstate)
{

    const Uint64 now = SDL_GetTicks();
    int i;
    int j;

    SDL_RenderClear(renderer);

    // Texture
    SDL_FRect rect;
    rect.w = rect.h = 48U;
    rect.x = (WINDOW_WIDTH / 2) - (rect.w / 2);
    rect.y = (WINDOW_HEIGHT / 2) - (rect.h / 2);

    SDL_RenderTexture(renderer, img, NULL, &rect);

    // Generate Palette
    if (prev_palette != palette_selection)
    {
        generate_palette(palette_selection);
        printf("Switched Palettes to %s\n", palette_types[palette_selection]);
    }

    // Selected palette underline
    SDL_SetRenderDrawColorHex(renderer, 0x818181);
    SDL_FRect underline = {PALETTE_X + 2 + (2 * palette_selection), PALETTE_Y - 1, 2, 1};
    SDL_RenderFillRect(renderer, &underline);
    for (i = 0; i < PALETTE_HEIGHT; i++)
    {
        for (j = 0; j < PALETTE_WIDTH; j++)
        {
            SDL_SetRenderDrawColorHex(renderer, color_matrix[i][j]);
            SDL_RenderPoint(renderer, PALETTE_X + j, PALETTE_Y + i);
        };
    };

    // Palette Selected Color
    SDL_FRect selected_color_display;
    selected_color_display.w = selected_color_display.h = 2U;
    selected_color_display.x = PALETTE_X;
    selected_color_display.y = PALETTE_Y - 3;
    SDL_SetRenderDrawColorHex(renderer, selected_color);
    SDL_RenderFillRect(renderer, &selected_color_display);

    memset(selected_color_coords, -1, sizeof(selected_color_coords));
    get_selected_color_coords();
    if (palette_selection == XTERM)
    {
        SDL_FRect selection_box;
        selection_box.x = selected_color_coords[0];
        selection_box.y = selected_color_coords[1] - 3;
        selection_box.w = selection_box.h = 4;
        if (selected_color_coords[0] == PALETTE_X)
        {
            SDL_SetRenderDrawColorHex(renderer, 0xffffff);
        }
        else
        {
            SDL_SetRenderDrawColorHex(renderer, 0xc0c0c0);
        }

        SDL_RenderRect(renderer, &selection_box);
        printf("drew rect\n");
    }
    else if (palette_selection == GREYSCALE)
    {
        SDL_SetRenderDrawColorHex(renderer, 0xff0000);
        SDL_RenderPoint(renderer, 1, selected_color_coords[1]);
    }
    else if (palette_selection == RGB_CUBE)
    {
        SDL_SetRenderDrawColorHex(renderer, selected_color);
        SDL_RenderPoint(renderer, 1, selected_color_coords[1]);
    }

    // Drawing
    if (keydown_state)
    {
        get_cursor_coords();
        int cursor_rel_x = cursor_coords[0];
        int cursor_rel_y = cursor_coords[1];
        // drawing region
        struct region drawing_region = {DRAWING_GRID_X, DRAWING_GRID_Y, DRAWING_GRID_WIDTH, DRAWING_GRID_HEIGHT};

        if (point_in_region(cursor_rel_x, cursor_rel_y, drawing_region))
        {
            int color = selected_color;
            add_pixel(cursor_rel_x - DRAWING_GRID_X, cursor_rel_y - DRAWING_GRID_Y, color, true);
        };
    }

    for (i = 0; i < DRAWING_GRID_HEIGHT; i++)
    {
        for (j = 0; j < DRAWING_GRID_WIDTH; j++)
        {
            if (pixel_buffer[i][j].filled)
            {
                SDL_SetRenderDrawColorHex(renderer, pixel_buffer[i][j].color);
                SDL_FRect pixel;
                pixel.w = 1U;
                pixel.h = 1U;
                pixel.x = pixel_buffer[i][j].x + DRAWING_GRID_X;
                pixel.y = pixel_buffer[i][j].y + DRAWING_GRID_Y;
                SDL_RenderFillRect(renderer, &pixel);
            }
        }
    }

    SDL_RenderPresent(renderer); // final frame render

    prev_palette = palette_selection;

    return SDL_APP_CONTINUE;
}

// shutdown / cleanup
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
}
