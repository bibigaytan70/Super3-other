#include "emu.h"
#include "video/poly.h"
#include <GLES3/gl3.h>
#include <vector>
#include <cstring>

// ============================================================================
// 1. PUENTE DE RENDERIZADO 3D (Model 2 poly.h -> OpenGL ES 3.0)
// ============================================================================

struct _poly_manager
{
    std::vector<uint8_t> extra_data;
};

struct M2GLVertex
{
    float x, y, z;
    float u, v;
};

static std::vector<M2GLVertex> g_m2_vertices;
static GLuint g_m2_program = 0;
static GLuint g_m2_vao = 0;
static GLuint g_m2_vbo = 0;
static bool g_m2_gl_inited = false;

static GLuint CompileM2Shader(GLenum type, const char* src)
{
    GLuint sh = glCreateShader(type);
    glShaderSource(sh, 1, &src, nullptr);
    glCompileShader(sh);
    GLint ok = 0;
    glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
    if (!ok)
    {
        glDeleteShader(sh);
        return 0;
    }
    return sh;
}

static void InitM2GLES()
{
    if (g_m2_gl_inited)
        return;

    static const char* vs = R"glsl(#version 300 es
        layout(location=0) in vec3 aPos;
        layout(location=1) in vec2 aTexCoord;
        out vec2 vTexCoord;
        void main() {
            gl_Position = vec4(aPos.xy, clamp(aPos.z, -1.0, 1.0), 1.0);
            vTexCoord = aTexCoord;
        }
    )glsl";

    static const char* fs = R"glsl(#version 300 es
        precision mediump float;
        in vec2 vTexCoord;
        out vec4 oColor;
        void main() {
            // Sombreado base con gradiente UV para visualizar geometría 3D de Model 2
            oColor = vec4(0.25 + 0.5 * fract(vTexCoord.x), 0.45 + 0.4 * fract(vTexCoord.y), 0.85, 1.0);
        }
    )glsl";

    GLuint v = CompileM2Shader(GL_VERTEX_SHADER, vs);
    GLuint f = CompileM2Shader(GL_FRAGMENT_SHADER, fs);
    if (!v || !f)
        return;

    g_m2_program = glCreateProgram();
    glAttachShader(g_m2_program, v);
    glAttachShader(g_m2_program, f);
    glLinkProgram(g_m2_program);
    glDeleteShader(v);
    glDeleteShader(f);

    GLint ok = 0;
    glGetProgramiv(g_m2_program, GL_LINK_STATUS, &ok);
    if (!ok)
    {
        glDeleteProgram(g_m2_program);
        g_m2_program = 0;
        return;
    }

    glGenVertexArrays(1, &g_m2_vao);
    glGenBuffers(1, &g_m2_vbo);
    g_m2_gl_inited = true;
}

// Convierte coordenadas de resolución nativa Sega Model 2 (496x384) a NDC (-1..1)
static inline M2GLVertex ConvertM2Vertex(const poly_vertex* v, const rectangle* cliprect)
{
    float width = 496.0f;
    float height = 384.0f;
    if (cliprect && (cliprect->max_x > cliprect->min_x) && (cliprect->max_y > cliprect->min_y))
    {
        width = static_cast<float>(cliprect->max_x - cliprect->min_x + 1);
        height = static_cast<float>(cliprect->max_y - cliprect->min_y + 1);
    }

    M2GLVertex out;
    out.x = (v->x / (width * 0.5f)) - 1.0f;
    out.y = 1.0f - (v->y / (height * 0.5f));
    out.z = v->p[0] * 0.0001f; // p[0] = pz en model2.c
    out.u = v->p[1];           // p[1] = pu en model2.c
    out.v = v->p[2];           // p[2] = pv en model2.c
    return out;
}

extern "C" {

poly_manager* poly_alloc(void* machine, int max_polys, size_t flags, uint8_t flags2)
{
    (void)machine;
    (void)max_polys;
    (void)flags2;
    auto* pm = new _poly_manager();
    pm->extra_data.resize(flags > 0 ? flags : 256, 0);
    return pm;
}

void poly_free(poly_manager* poly)
{
    delete poly;
}

void poly_wait(poly_manager* poly, const char* debug_reason)
{
    (void)poly;
    (void)debug_reason;
}

void* poly_get_extra_data(poly_manager* poly)
{
    if (!poly)
        return nullptr;
    return poly->extra_data.data();
}

uint32_t poly_render_triangle(
    poly_manager* poly,
    void* dest,
    const rectangle* cliprect,
    poly_draw_scanline_func callback,
    int paramcount,
    const poly_vertex* v1,
    const poly_vertex* v2,
    const poly_vertex* v3)
{
    (void)poly;
    (void)dest;
    (void)callback;
    (void)paramcount;
    if (!v1 || !v2 || !v3)
        return 0;

    g_m2_vertices.push_back(ConvertM2Vertex(v1, cliprect));
    g_m2_vertices.push_back(ConvertM2Vertex(v2, cliprect));
    g_m2_vertices.push_back(ConvertM2Vertex(v3, cliprect));
    return 1;
}

uint32_t poly_render_quad(
    poly_manager* poly,
    void* dest,
    const rectangle* cliprect,
    poly_draw_scanline_func callback,
    int paramcount,
    const poly_vertex* v1,
    const poly_vertex* v2,
    const poly_vertex* v3,
    const poly_vertex* v4)
{
    if (!v1 || !v2 || !v3 || !v4)
        return 0;

    // Divide el quad de Model 2 en 2 triángulos para OpenGL ES
    poly_render_triangle(poly, dest, cliprect, callback, paramcount, v1, v2, v3);
    poly_render_triangle(poly, dest, cliprect, callback, paramcount, v1, v3, v4);
    return 2;
}

// Llamar a esta función al final del frame en gles_presenter.cpp o gles_stub_render3d.cpp
void Model2_FlushGLESFrame(void)
{
    if (g_m2_vertices.empty())
        return;

    if (!g_m2_gl_inited)
        InitM2GLES();
    if (!g_m2_gl_inited)
    {
        g_m2_vertices.clear();
        return;
    }

    glUseProgram(g_m2_program);
    glBindVertexArray(g_m2_vao);
    glBindBuffer(GL_ARRAY_BUFFER, g_m2_vbo);
    glBufferData(GL_ARRAY_BUFFER, g_m2_vertices.size() * sizeof(M2GLVertex), g_m2_vertices.data(), GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(M2GLVertex), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(M2GLVertex), (void*)(sizeof(float) * 3));

    glEnable(GL_DEPTH_TEST);
    glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(g_m2_vertices.size()));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glUseProgram(0);

    g_m2_vertices.clear();
}

// ============================================================================
// 2. PUENTE DE MEMORIA PARA CPU i960 Y MODEL 2
// ============================================================================

UINT8 memory_read_byte_8le(const address_space* space, offs_t address)
{
    if (!space || !space->raw_memory) return 0;
    return space->raw_memory[address];
}

void memory_write_byte_8le(const address_space* space, offs_t address, UINT8 data)
{
    if (!space || !space->raw_memory) return;
    space->raw_memory[address] = data;
}

UINT16 memory_read_word_16le(const address_space* space, offs_t address)
{
    if (!space || !space->raw_memory) return 0;
    UINT16 val = 0;
    std::memcpy(&val, &space->raw_memory[address], sizeof(UINT16));
    return val;
}

void memory_write_word_16le(const address_space* space, offs_t address, UINT16 data)
{
    if (!space || !space->raw_memory) return;
    std::memcpy(&space->raw_memory[address], &data, sizeof(UINT16));
}

UINT32 memory_read_dword_32le(const address_space* space, offs_t address)
{
    if (!space || !space->raw_memory) return 0;
    UINT32 val = 0;
    std::memcpy(&val, &space->raw_memory[address], sizeof(UINT32));
    return val;
}

void memory_write_dword_32le(const address_space* space, offs_t address, UINT32 data)
{
    if (!space || !space->raw_memory) return;
    std::memcpy(&space->raw_memory[address], &data, sizeof(UINT32));
}

UINT16 memory_decrypted_read_word(const address_space* space, offs_t address)
{
    return memory_read_word_16le(space, address);
}

UINT32 memory_decrypted_read_dword(const address_space* space, offs_t address)
{
    return memory_read_dword_32le(space, address);
}

UINT8 memory_raw_read_byte(const address_space* space, offs_t address)
{
    return memory_read_byte_8le(space, address);
}

UINT16 memory_raw_read_word(const address_space* space, offs_t address)
{
    return memory_read_word_16le(space, address);
}

UINT32 memory_raw_read_dword(const address_space* space, offs_t address)
{
    return memory_read_dword_32le(space, address);
}

} // extern "C"
