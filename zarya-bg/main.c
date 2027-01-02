#include <stdio.h>
#include <stdlib.h>
#include <jpeglib.h>
#include <xcb/xcb.h>


int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Использование: %s <картинка.jpg>\n", argv[0]);
        return 1;
    }

    FILE *img_file = fopen(argv[1], "rb");
    if (!img_file)
    {
        perror(argv[1]);
        return 1;
    }

    struct jpeg_decompress_struct ci;
    struct jpeg_error_mgr jpeg_err;
    ci.err = jpeg_std_error(&jpeg_err);
    jpeg_create_decompress(&ci);
    jpeg_stdio_src(&ci, img_file);
    jpeg_read_header(&ci, TRUE);
    ci.out_color_space = JCS_RGB;
    jpeg_start_decompress(&ci);

    unsigned img_width = ci.output_width;
    unsigned img_height = ci.output_height;
    unsigned char *rgb = malloc((size_t)img_width * img_height * 3);

    while (ci.output_scanline < img_height)
    {
        JSAMPROW row = rgb + (size_t)ci.output_scanline * img_width * 3;
        jpeg_read_scanlines(&ci, &row, 1);
    }

    jpeg_finish_decompress(&ci);
    jpeg_destroy_decompress(&ci);
    fclose(img_file);

    xcb_connection_t *conn = xcb_connect(NULL, NULL);
    xcb_screen_t *screen = xcb_setup_roots_iterator(xcb_get_setup(conn)).data;
    unsigned screen_width = screen->width_in_pixels;
    unsigned screen_height = screen->height_in_pixels;

    unsigned char *pixels = malloc((size_t)screen_width * screen_height * 4);
    double scale = (double)screen_width / img_width > (double)screen_height / img_height ? (double)screen_width / img_width : (double)screen_height / img_height;
    double offset_x = (screen_width - img_width * scale) / 2.0;
    double offset_y = (screen_height - img_height * scale) / 2.0;

    for (unsigned y = 0; y < screen_height; y++)
    {
        int src_y = (int)((y + 0.5 - offset_y) / scale);
        if (src_y < 0) {src_y = 0;}
        if (src_y >= (int)img_height) {src_y = (int)img_height - 1;}
        for (unsigned x = 0; x < screen_width; x++)
        {
            int src_x = (int)((x + 0.5 - offset_x) / scale);
            if (src_x < 0) {src_x = 0;}
            if (src_x >= (int)img_width) {src_x = (int)img_width - 1;}
            unsigned char *p = rgb + ((size_t)src_y * img_width + src_x) * 3;
            unsigned char *d = pixels + ((size_t)y * screen_width + x) * 4;
            d[0] = p[2];
            d[1] = p[1];
            d[2] = p[0];
            d[3] = 0;
        }
    }
    free(rgb);

    xcb_pixmap_t pixmap = xcb_generate_id(conn);
    xcb_gcontext_t gc = xcb_generate_id(conn);
    xcb_create_pixmap(conn, screen->root_depth, pixmap, screen->root, screen_width, screen_height);
    xcb_create_gc(conn, gc, pixmap, 0, NULL);
    xcb_put_image(conn, XCB_IMAGE_FORMAT_Z_PIXMAP, pixmap, gc, screen_width, screen_height, 0, 0, 0, screen->root_depth, screen_width * screen_height * 4, pixels);
    xcb_change_window_attributes(conn, screen->root, XCB_CW_BACK_PIXMAP, &pixmap);
    xcb_clear_area(conn, 0, screen->root, 0, 0, screen_width, screen_height);
    xcb_flush(conn);
    free(xcb_get_input_focus_reply(conn, xcb_get_input_focus(conn), NULL));
    free(pixels);
    xcb_disconnect(conn);
}
