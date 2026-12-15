#define SDL_MAIN_USE_CALLBACKS 1
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <dirent.h>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <GLES3/gl3.h>
#include <emscripten.h>
#include <ctype.h>

// SDL base
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;
static SDL_Surface *render_surface = NULL;
static SDL_Texture *img = NULL;

static SDL_Renderer *window_renderer = NULL;
static SDL_Texture *window_texture = NULL;

static SDL_GLContext gl_context = NULL;

static GLuint screen_texture = 0;
static GLuint shader_program = 0;
static GLuint vao = 0;
static GLuint vbo = 0;

char *shader_file = NULL;
bool shader_state = true;
bool requested_shader_state = true;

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

// shaders

char *load_shader(const char *path)
{
    FILE *file = fopen(path, "rb");
    if (!file)
    {
        printf("Failed to open shader: %s\n", path);
        return NULL;
    }

    fseek(file, 0, SEEK_END);
    long size = ftell(file);
    rewind(file);

    char *source = malloc(size + 1);
    if (!source)
    {
        fclose(file);
        return NULL;
    }

    fread(source, 1, size, file);
    source[size] = '\0';

    fclose(file);
    return source;
}

char *preprocess_shader(GLenum type, const char *source)
{
    if (!source)
    {
        return NULL;
    }

    bool is_fragment = (type == GL_FRAGMENT_SHADER);

    size_t source_length = strlen(source);

    // add room for changes
    if (source_length > (SIZE_MAX - 4096) / 2)
    {
        return NULL;
    }

    size_t capacity = source_length * 2 + 4096;

    char *output = calloc(capacity, 1);
    if (!output)
    {
        return NULL;
    }

    size_t offset = 0;
    const char *p = source;

    bool lum_macro_active = false;
    bool lum_undef_inserted = false;

    while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n')
    {
        p++;
    }
    // remove existing version
    if (strncmp(p, "#version", 8) == 0)
    {
        while (*p && *p != '\n')
            p++;

        if (*p == '\n')
            p++;
    }

    // version compat header
    offset += sprintf(output + offset,
                      "#version 300 es\n%s",
                      is_fragment
                          ? "#define FRAGMENT\nprecision highp float;\nprecision highp int;\n"
                          : "#define VERTEX\n");

    // line by line process
    while (*p)
    {
        const char *line_start = p;

        while (*p && *p != '\n')
        {
            p++;
        }

        size_t line_length = (size_t)(p - line_start);

        if (*p == '\n')
        {
            p++;
        }

        char *line = malloc(line_length + 128);
        if (!line)
        {
            free(output);
            return NULL;
        }

        memcpy(line, line_start, line_length);
        line[line_length] = '\0';

        // replace lum (broke crt-geom.glsl)

        char *directive = line;

        while (*directive == ' ' || *directive == '\t')
        {
            directive++;
        }

        if (strncmp(directive, "#define", 7) == 0 &&
            (directive[7] == ' ' || directive[7] == '\t'))
        {
            directive += 7;

            while (*directive == ' ' || *directive == '\t')
            {
                directive++;
            }

            if (strncmp(directive, "lum", 3) == 0 &&
                !(isalnum((unsigned char)directive[3]) ||
                  directive[3] == '_'))
            {
                lum_macro_active = true;
            }
        }
        else if (strncmp(directive, "#undef", 6) == 0 &&
                 (directive[6] == ' ' || directive[6] == '\t'))
        {
            directive += 6;

            while (*directive == ' ' || *directive == '\t')
            {
                directive++;
            }

            if (strncmp(directive, "lum", 3) == 0 &&
                !(isalnum((unsigned char)directive[3]) ||
                  directive[3] == '_'))
            {
                lum_macro_active = false;
            }
        }

        // remove pragmas
        if (strncmp(directive, "#pragma parameter", 17) == 0)
        {
            free(line);
            continue;
        }

        // undef lum before sat
        if (is_fragment &&
            lum_macro_active &&
            !lum_undef_inserted &&
            strstr(line, "vec3 saturation") != NULL)
        {
            const char *undef_directive = "#undef lum\n";
            size_t undef_length = strlen(undef_directive);

            memcpy(output + offset, undef_directive, undef_length);
            offset += undef_length;

            lum_macro_active = false;
            lum_undef_inserted = true;
        }

        // attr -> in (vertex shader).
        char *pos;

        if (!is_fragment)
        {
            pos = strstr(line, "attribute");

            if (pos &&
                (pos == line || !isalnum((unsigned char)pos[-1])) &&
                (pos[9] == ' ' || pos[9] == '\t'))
            {
                memcpy(pos, "in       ", 9);
            }
        }

        // varying -> in (frag) / out (vertex).
        pos = strstr(line, "varying");

        if (pos &&
            (pos == line || !isalnum((unsigned char)pos[-1])) &&
            (pos[7] == ' ' || pos[7] == '\t'))
        {
            memcpy(pos, is_fragment ? "in     " : "out    ", 7);
        }

        // texture2D -> texture.
        while ((pos = strstr(line, "texture2D")) != NULL)
        {
            memcpy(pos, "texture", 7);
            memmove(pos + 7, pos + 9, strlen(pos + 9) + 1);
        }

        // gl_FragColor -> FragColor.
        while ((pos = strstr(line, "gl_FragColor")) != NULL)
        {
            memcpy(pos, "FragColor", 9);
            memmove(pos + 9, pos + 12, strlen(pos + 12) + 1);
        }
        if (is_fragment)
        {
            const char *old_declaration = "out vec4 FragColor";

            pos = strstr(line, old_declaration);

            if (pos && !strstr(line, "layout"))
            {
                const char *replacement =
                    "layout(location = 0) out vec4 FragColor";

                size_t old_length = strlen(old_declaration);
                size_t new_length = strlen(replacement);

                size_t remaining_length = strlen(pos + old_length);

                memmove(pos + new_length, pos + old_length, remaining_length + 1);

                memcpy(pos, replacement, new_length);
            }
        }

        // add transformed line
        size_t transformed_length = strlen(line);

        memcpy(output + offset, line, transformed_length);
        offset += transformed_length;

        output[offset++] = '\n';

        free(line);
    }

    output[offset] = '\0';

    return output;
}

GLuint compile_shader(GLenum type, const char *source)
{
    char *processed = preprocess_shader(type, source);

    if (!processed)
    {
        return 0;
    }

    GLuint shader = glCreateShader(type);

    glShaderSource(shader, 1, (const char **)&processed, NULL);
    char *line = processed;
    int line_number = 1;

    while (*line)
    {
        char *end = strchr(line, '\n');

        if (end)
        {
            *end = '\0';
        }

        if (line_number >= 365 && line_number <= 380)
        {
            SDL_Log("%d: %s", line_number, line);
        }

        if (!end)
        {
            break;
        }

        line = end + 1;
        line_number++;
    }
    glCompileShader(shader);

    GLint success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);

    if (!success)
    {
        char log[4096];

        glGetShaderInfoLog(shader, sizeof(log), NULL, log);

        SDL_Log("Shader compilation failed:\n%s", log);

        glDeleteShader(shader);
        shader = 0;
    }

    free(processed);

    return shader;
}

bool init_shader(char *file)
{
    char *shader_source = load_shader(file);

    if (!shader_source)
    {
        free(shader_source);
        return false;
    }

    GLuint vertex = compile_shader(GL_VERTEX_SHADER, shader_source);

    GLuint fragment = compile_shader(GL_FRAGMENT_SHADER, shader_source);

    free(shader_source);

    if (!vertex || !fragment)
    {
        return false;
    }

    shader_program = glCreateProgram();

    glAttachShader(shader_program, vertex);
    glAttachShader(shader_program, fragment);

    glBindAttribLocation(shader_program, 0, "VertexCoord");
    glBindAttribLocation(shader_program, 1, "TexCoord");

    glLinkProgram(shader_program);

    GLint success;

    glGetProgramiv(shader_program, GL_LINK_STATUS, &success);

    if (!success)
    {
        char log[1024];

        glGetProgramInfoLog(shader_program, sizeof(log), NULL, log);

        SDL_Log("Shader linking failed: %s", log);

        glDeleteProgram(shader_program);
        shader_program = 0;
    }

    glDeleteShader(vertex);
    glDeleteShader(fragment);

    return success;
}

void init_quad(void)
{
    const float vertices[] = {
        -1.0f, -1.0f, 0.0f, 1.0f,
        1.0f, -1.0f, 1.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 0.0f,

        -1.0f, -1.0f, 0.0f, 1.0f,
        1.0f, 1.0f, 1.0f, 0.0f,
        -1.0f, 1.0f, 0.0f, 0.0f};

    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    glGenBuffers(1, &vbo);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);

    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)0);

    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *)(2 * sizeof(float)));

    glEnableVertexAttribArray(1);

    glBindVertexArray(0);
}

void init_screen_texture(void)
{
    glGenTextures(1, &screen_texture);

    glBindTexture(GL_TEXTURE_2D, screen_texture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, WINDOW_WIDTH, WINDOW_HEIGHT,
                 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

void destroy_gl_resources(void)
{
    if (!gl_context)
    {
        return;
    }

    SDL_GL_MakeCurrent(window, gl_context);

    if (screen_texture)
        glDeleteTextures(1, &screen_texture);

    if (shader_program)
        glDeleteProgram(shader_program);

    if (vbo)
        glDeleteBuffers(1, &vbo);

    if (vao)
        glDeleteVertexArrays(1, &vao);

    screen_texture = 0;
    shader_program = 0;
    vbo = 0;
    vao = 0;

    SDL_GL_DestroyContext(gl_context);
    gl_context = NULL;
}

bool create_window_mode(bool use_shader, int width, int height)
{
    Uint32 flags = SDL_WINDOW_RESIZABLE;

    if (use_shader)
    {
        SDL_GL_SetAttribute(
            SDL_GL_CONTEXT_PROFILE_MASK,
            SDL_GL_CONTEXT_PROFILE_ES);

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

        flags |= SDL_WINDOW_OPENGL;
    }

    window = SDL_CreateWindow(
        "Pixlr | Pixel Art Maker",
        width,
        height,
        flags);

    if (!window)
    {
        SDL_Log("Window creation failed: %s", SDL_GetError());
        return false;
    }

    if (use_shader)
    {
        gl_context = SDL_GL_CreateContext(window);

        if (!gl_context)
        {
            SDL_Log("OpenGL context failed: %s", SDL_GetError());
            SDL_DestroyWindow(window);
            window = NULL;
            return false;
        }

        SDL_GL_SetSwapInterval(1);

        if (!init_shader(shader_file))
        {
            SDL_Log("Shader initialization failed.");
            destroy_gl_resources();
            SDL_DestroyWindow(window);
            window = NULL;
            return false;
        }

        init_quad();
        init_screen_texture();
    }
    else
    {
        window_renderer = SDL_CreateRenderer(window, NULL);

        if (!window_renderer)
        {
            SDL_Log("Window renderer creation failed: %s", SDL_GetError());
            SDL_DestroyWindow(window);
            window = NULL;
            return false;
        }

        window_texture = SDL_CreateTexture(
            window_renderer,
            SDL_PIXELFORMAT_RGBA32,
            SDL_TEXTUREACCESS_STREAMING,
            WINDOW_WIDTH,
            WINDOW_HEIGHT);

        if (!window_texture)
        {
            SDL_Log("Window texture creation failed: %s", SDL_GetError());

            SDL_DestroyRenderer(window_renderer);
            window_renderer = NULL;

            SDL_DestroyWindow(window);
            window = NULL;

            return false;
        }

        SDL_SetTextureScaleMode(window_texture, SDL_SCALEMODE_NEAREST);
    }

    return true;
}

bool set_render_mode(bool use_shader)
{
    if (use_shader == shader_state)
    {
        return true;
    }

    int width = WINDOW_WIDTH;
    int height = WINDOW_HEIGHT;

    SDL_GetWindowSize(window, &width, &height);

    if (window_texture)
    {
        SDL_DestroyTexture(window_texture);
        window_texture = NULL;
    }

    if (window_renderer)
    {
        SDL_DestroyRenderer(window_renderer);
        window_renderer = NULL;
    }

    if (gl_context)
    {
        destroy_gl_resources();
    }

    if (window)
    {
        SDL_DestroyWindow(window);
        window = NULL;
    }

    if (!create_window_mode(use_shader, width, height))
    {
        return false;
    }

    shader_state = use_shader;

    return true;
}

void render_direct(void)
{
    // upload offscreen to window texture
    if (!SDL_UpdateTexture(
            window_texture,
            NULL,
            render_surface->pixels,
            render_surface->pitch))
    {
        SDL_Log("Texture update failed: %s", SDL_GetError());
        return;
    }

    int width;
    int height;

    SDL_GetCurrentRenderOutputSize(window_renderer, &width, &height);

    // maintain aspect ratio
    int viewport_size = width < height ? width : height;

    SDL_FRect rect = {
        (width - viewport_size) / 2.0f,
        (height - viewport_size) / 2.0f,
        (float)viewport_size,
        (float)viewport_size};

    SDL_SetRenderDrawColorHex(window_renderer, 0x000000);
    SDL_RenderClear(window_renderer);

    SDL_RenderTexture(window_renderer, window_texture, NULL, &rect);

    SDL_RenderPresent(window_renderer);
}

// SDL surface -> OpenGL
void upload_screen_texture(void)
{
    if (!SDL_LockSurface(render_surface))
    {
        SDL_Log("Surface lock failed: %s", SDL_GetError());
        return;
    }

    glBindTexture(GL_TEXTURE_2D, screen_texture);

    glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
    glPixelStorei(GL_UNPACK_ROW_LENGTH, render_surface->pitch / 4);

    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, WINDOW_WIDTH, WINDOW_HEIGHT,
                    GL_RGBA, GL_UNSIGNED_BYTE, render_surface->pixels);

    glPixelStorei(GL_UNPACK_ROW_LENGTH, 0);

    SDL_UnlockSurface(render_surface);
}

// shader post-processing

void render_shader(void)
{
    int width;
    int height;

    SDL_GetWindowSizeInPixels(window, &width, &height);

    int viewport_size = width < height ? width : height;

    int viewport_x = (width - viewport_size) / 2;
    int viewport_y = (height - viewport_size) / 2;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glViewport(0, 0, width, height);

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glViewport(viewport_x, viewport_y, viewport_size, viewport_size);

    glUseProgram(shader_program);

    // texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, screen_texture);

    glUniform1i(glGetUniformLocation(shader_program, "Texture"), 0);

    // shader dimensions
    glUniform2f(glGetUniformLocation(shader_program, "TextureSize"), WINDOW_WIDTH, WINDOW_HEIGHT);

    glUniform2f(glGetUniformLocation(shader_program, "InputSize"), WINDOW_WIDTH, WINDOW_HEIGHT);

    glUniform2f(glGetUniformLocation(shader_program, "OutputSize"), (float)viewport_size, (float)viewport_size);

    // identity matrix
    const float identity_matrix[16] = {
        1, 0, 0, 0,
        0, 1, 0, 0,
        0, 0, 1, 0,
        0, 0, 0, 1};

    glUniformMatrix4fv(glGetUniformLocation(shader_program, "MVPMatrix"), 1, GL_FALSE, identity_matrix);

    // fullscreen quad
    glBindVertexArray(vao);

    glDrawArrays(GL_TRIANGLES, 0, 6);

    SDL_GL_SwapWindow(window);
}

EMSCRIPTEN_KEEPALIVE
void swap_shader(char *file)
{
    if (!shader_state || !gl_context)
    {
        return;
    }

    char *new_file = strdup(file);

    if (!new_file)
        return;

    if (!init_shader(new_file))
    {
        free(new_file);
        return;
    }

    free(shader_file);
    shader_file = new_file;
}

EMSCRIPTEN_KEEPALIVE
void toggle_shader(bool state)
{
    // requesting shader_state to not crash in middle of frame
    SDL_Log("toggle_shader called: %d", state);
    requested_shader_state = state;
}
EMSCRIPTEN_KEEPALIVE
char *get_shader_list(void)
{
    DIR *d;
    struct dirent *dir;
    char *full_path = malloc(1);
    if (!full_path)
        return NULL;
    full_path[0] = '\0';
    d = opendir("./shaders");
    if (!d)
    {
        free(full_path);
        return NULL;
    }
    while ((dir = readdir(d)) != NULL)
    {
        if (dir->d_type == DT_REG)
        {
            size_t current_len = strlen(full_path);
            size_t filename_len = strlen(dir->d_name);

            char *temp = realloc(full_path, current_len + filename_len + 2);

            if (!temp)
            {
                free(full_path);
                closedir(d);
                return NULL;
            }
            full_path = temp;
            if (current_len > 0)
            {
                strcat(full_path, ",");
            }
            strcat(full_path, dir->d_name);
        }
    }
    closedir(d);
    return full_path;
}
EMSCRIPTEN_KEEPALIVE
char *get_current_shader()
{
    return shader_file;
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

    // init shader
    shader_file = strdup("./shaders/crt-mattias.glsl");

    if (!shader_file)
    {
        SDL_Log("Shader path allocation failed.");
        return SDL_APP_FAILURE;
    }

    //
    render_surface = SDL_CreateSurface(WINDOW_WIDTH, WINDOW_HEIGHT, SDL_PIXELFORMAT_RGBA32);

    if (!render_surface)
    {
        SDL_Log("Surface creation failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    // renderer for OpenGL/SDL Direct
    renderer = SDL_CreateSoftwareRenderer(render_surface);

    if (!renderer)
    {
        SDL_Log("Renderer creation failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    if (!create_window_mode(shader_state, WINDOW_WIDTH, WINDOW_HEIGHT))
    {
        return SDL_APP_FAILURE;
    }

    // bg image
    img = SDL_LoadTexture(renderer, "./assets/base.4.png");

    if (!img)
    {
        SDL_Log("Image loading failed: %s", SDL_GetError());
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

    if (requested_shader_state != shader_state)
    {
        SDL_Log("Switching rendering mode: %d", requested_shader_state);

        if (!set_render_mode(requested_shader_state))
            return SDL_APP_FAILURE;
    }

    SDL_RenderPresent(renderer);

    // show w/ direct or OpenGl
    if (shader_state)
    {
        upload_screen_texture();
        render_shader();
    }
    else
    {
        render_direct();
    }

    prev_palette = palette_selection;

    return SDL_APP_CONTINUE;
}

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    if (img)
    {
        SDL_DestroyTexture(img);
    }

    if (window_texture)
    {
        SDL_DestroyTexture(window_texture);
    }

    if (window_renderer)
    {
        SDL_DestroyRenderer(window_renderer);
    }

    if (renderer)
    {
        SDL_DestroyRenderer(renderer);
    }

    if (render_surface)
    {
        SDL_DestroySurface(render_surface);
    }

    if (gl_context)
    {
        destroy_gl_resources();
    }

    if (window)
    {
        SDL_DestroyWindow(window);
    }

    free(shader_file);
    shader_file = NULL;

    SDL_Quit();
}
