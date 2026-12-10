#ifndef __POLY_H__
#define __POLY_H__

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#ifndef MAX_VERTEX_PARAMS
#define MAX_VERTEX_PARAMS 6
#endif

typedef struct _poly_manager poly_manager;

typedef struct _poly_vertex poly_vertex;
struct _poly_vertex
{
    float x;
    float y;
    float p[MAX_VERTEX_PARAMS];
};

typedef struct _poly_extent poly_extent;
struct _poly_extent
{
    int16_t startx;
    int16_t stopx;
    struct
    {
        float start;
        float dpdx;
    } param[MAX_VERTEX_PARAMS];
};

typedef void (*poly_draw_scanline_func)(void *dest, int32_t scanline, const poly_extent *extent, const void *extradata, int threadid);

/* Funciones puente que conectan Model 2 con el renderizador de Super3 (OpenGL ES) */
poly_manager *poly_alloc(void *machine, int max_polys, size_t flags, uint8_t flags2);
void poly_free(poly_manager *poly);
void poly_wait(poly_manager *poly, const char *debug_reason);
void *poly_get_extra_data(poly_manager *poly);

uint32_t poly_render_triangle(
    poly_manager *poly,
    void *dest,
    const rectangle *cliprect,
    poly_draw_scanline_func callback,
    int paramcount,
    const poly_vertex *v1,
    const poly_vertex *v2,
    const poly_vertex *v3
);

uint32_t poly_render_quad(
    poly_manager *poly,
    void *dest,
    const rectangle *cliprect,
    poly_draw_scanline_func callback,
    int paramcount,
    const poly_vertex *v1,
    const poly_vertex *v2,
    const poly_vertex *v3,
    const poly_vertex *v4
);

#ifdef __cplusplus
}
#endif

#endif /* __POLY_H__ */
