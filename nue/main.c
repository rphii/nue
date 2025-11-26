#include <rltui.h>
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>


#define MAX_EDGE    80

typedef enum {
    DRAW_NONE,
    DRAW_SET,
    DRAW_CLEAR,
} Draw_List;

char *draw_list_cstr(Draw_List id) {
    switch(id) {
        case DRAW_CLEAR: return "clear";
        case DRAW_SET: return "set";
        default: return "none";
    }
}

typedef struct Nue {
    Tui_Sync sync;
    Tui_Core_Callbacks callbacks;
    struct Tui_Core *tui;

    So render_buf;

    bool draw_on;
    Draw_List draw_single;
    Draw_List draw_sel;
    Tui_Point pt_cursor;
    Tui_Rect rc_pos;
    Tui_Rect rc_field;
    bool pixels[MAX_EDGE * MAX_EDGE];
    //▀

} Nue;

bool nue_input(Tui_Input *input, bool *flush, void *user) {
    Nue *nue = user;
    bool update = false;
    switch(input->id) {
        case INPUT_TEXT: {
            switch(input->text.val) {
                case 'q': {
                    tui_core_quit(nue->tui);
                } break;
                case 'h': {
                    if(nue->pt_cursor.x) {
                        --nue->pt_cursor.x;
                    } else {
                        nue->pt_cursor.x = MAX_EDGE-1;
                    }
                    update = true;
                } break;
                case 'j': {
                    if(++nue->pt_cursor.y >= MAX_EDGE) {
                        nue->pt_cursor.y = 0;
                    }
                    update = true;
                } break;
                case 'k': {
                    if(nue->pt_cursor.y) {
                        --nue->pt_cursor.y;
                    } else {
                        nue->pt_cursor.y = MAX_EDGE-1;
                    }
                    update = true;
                } break;
                case 'l': {
                    if(++nue->pt_cursor.x >= MAX_EDGE) {
                        nue->pt_cursor.x = 0;
                    }
                    update = true;
                } break;
                case '1': {
                    nue->draw_sel = DRAW_SET;
                    nue->draw_on = true;
                    update = true;
                } break;
                case '2': {
                    nue->draw_sel = DRAW_CLEAR;
                    nue->draw_on = true;
                    update = true;
                } break;
                case ' ': {
                    nue->draw_on ^= true;
                    update = true;
                } break;
                case 'x': {
                    nue->draw_single = DRAW_SET;
                    update = true;
                } break;
                case 'c': {
                    nue->draw_single = DRAW_CLEAR;
                    update = true;
                } break;
            }
        } break;
        case INPUT_CODE: {
            switch(input->code) {
                case KEY_CODE_ESC: {
                    nue->draw_on = false;
                    update = true;
                } break;
                default: break;
            }
        } break;
        case INPUT_MOUSE: {
            if(tui_rect_encloses_point(nue->rc_field, input->mouse.pos)) {
                if(input->mouse.scroll > 0) {
                    if(input->shift) {
                        if(++nue->pt_cursor.x >= MAX_EDGE) {
                            nue->pt_cursor.x = 0;
                        }
                    } else {
                        if(++nue->pt_cursor.y >= MAX_EDGE) {
                            nue->pt_cursor.y = 0;
                        }
                    }
                }
                if(input->mouse.scroll < 0) {
                    if(input->shift) {
                        if(nue->pt_cursor.x) {
                            --nue->pt_cursor.x;
                        } else {
                            nue->pt_cursor.x = MAX_EDGE-1;
                        }
                    } else {
                        if(nue->pt_cursor.y) {
                            --nue->pt_cursor.y;
                        } else {
                            nue->pt_cursor.y = MAX_EDGE-1;
                        }
                    }
                }
                if(input->mouse.m.down) {
                    Tui_Point pt = tui_rect_project_point(nue->rc_field, input->mouse.pos);
                    pt.y *= 2;
                    if(input->alt) ++pt.y;
                    nue->pt_cursor = pt;
                }
                if(input->mouse.l.down) {
                    //nue->draw_on = DRAW_SET;
                    //Tui_Point pt = nue->pt_cursor;
                    //nue->pixels[pt.y * MAX_EDGE + pt.x] = true;
                }
                if(input->mouse.r.down) {
                    //nue->draw_on = DRAW_CLEAR;
                    //Tui_Point pt = nue->pt_cursor;
                    //nue->pixels[pt.y * MAX_EDGE + pt.x] = false;
                }
                update = true;
            }
        } break;
        default: break;
    }
    return update;
}

bool nue_update(void *user) {
    Nue *nue = user;

    Draw_List draw = DRAW_NONE;
    if(nue->draw_on) {
        draw = nue->draw_sel;
    }
    if(nue->draw_single) {
        draw = nue->draw_single;
        nue->draw_single = DRAW_NONE;
    }

    if(draw == DRAW_SET) {
        Tui_Point pt = nue->pt_cursor;
        nue->pixels[pt.y * MAX_EDGE + pt.x] = true;
    }
    if(draw == DRAW_CLEAR) {
        Tui_Point pt = nue->pt_cursor;
        nue->pixels[pt.y * MAX_EDGE + pt.x] = false;
    }

    return false;
}

void nue_render(Tui_Buffer *buffer, void *user) {
    Nue *nue = user;

    so_clear(&nue->render_buf);
    char *draw_select = draw_list_cstr(nue->draw_sel);
    Draw_List draw_mode = nue->draw_on ? nue->draw_sel : DRAW_NONE;
    so_fmt(&nue->render_buf, "(%u,%u)  %s (%s)", nue->pt_cursor.x, nue->pt_cursor.y, draw_select, nue->draw_on ? "on" : "off");

    tui_buffer_draw(buffer, nue->rc_pos, 0, 0, 0, nue->render_buf);

    Tui_Rect rc_px = nue->rc_field;
    rc_px.dim.y = 1;
    rc_px.dim.x = 1;
    Tui_Color px_fg = {0};
    Tui_Color px_bg = {0};
    px_fg.type = TUI_COLOR_8;
    px_bg.type = TUI_COLOR_8;
    bool cursor_drawn = false;
    for(size_t y = 0; y < MAX_EDGE; y += 2) {
        rc_px.anc.x = 0;
        for(size_t x = 0; x < MAX_EDGE; ++x) {
            Tui_Point pt_top = { x, y };
            Tui_Point pt_bot = { x, y + 1 };
            bool top = nue->pixels[y * MAX_EDGE + x];
            bool bot = nue->pixels[(y + 1) * MAX_EDGE + x];
            //▀
            px_fg.col8 = top ? 7 : 0;
            px_bg.col8 = bot ? 7 : 0;
            if(!tui_point_cmp(pt_top, nue->pt_cursor)) {
                px_fg.col8 = top ? 6 : 4;
                if(draw_mode == DRAW_CLEAR) px_fg.col8 = 1;
                if(draw_mode == DRAW_SET) px_fg.col8 = 2;
                cursor_drawn = true;
            }
            if(!tui_point_cmp(pt_bot, nue->pt_cursor)) {
                px_bg.col8 = bot ? 6 : 4;
                if(draw_mode == DRAW_CLEAR) px_bg.col8 = 1;
                if(draw_mode == DRAW_SET) px_bg.col8 = 2;
                cursor_drawn = true;
            }
            tui_buffer_draw(buffer, rc_px, &px_fg, &px_bg, 0, so("▀"));
            ++rc_px.anc.x;
        }
        ++rc_px.anc.y;
    }

}

void nue_resized(Tui_Point size, Tui_Point pixels, void *user) {

    Nue *nue = user;
    nue->rc_pos.anc.y = 0;
    nue->rc_pos.anc.x = 0;
    nue->rc_pos.dim.y = 1;
    nue->rc_pos.dim.x = size.x;

    nue->rc_field.anc.y = 1;
    nue->rc_field.anc.x = 0;
    nue->rc_field.dim.y = MAX_EDGE / 2;
    nue->rc_field.dim.x = MAX_EDGE;

}

int main(void) {

    Nue nue = {
        .callbacks.input = nue_input,
        .callbacks.update = nue_update,
        .callbacks.render = nue_render,
        .callbacks.resized = nue_resized,
        .tui = tui_core_new(),
        .draw_sel = DRAW_SET,
    };

    int x, y, ch;
    unsigned char *data = stbi_load("nonogram.png", &x, &y, &ch, 0);
    if(data && ch == 3) {
        for(size_t yy = 0; yy < x; ++yy) {
            for(size_t xx = 0; xx < x; ++xx) {
                nue.pixels[yy * MAX_EDGE + xx] = data[yy * x * ch + xx * ch];
            }
        }
    } else {
        printf("data %p, %ux%ux%u failed to load\n", data, x, y, ch);
        getchar();
    }

    tui_enter();
    tui_core_init(nue.tui, &nue.callbacks, &nue.sync, &nue);
    while(tui_core_loop(nue.tui)) {}
    tui_core_free(nue.tui);
    tui_exit();

    return 0;
}

