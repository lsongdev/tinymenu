#include "core/tm_ui.h"
#include "popups/tm_digit_popup.h"

//---------------------------------------------------------DigitWin页面---------------------------------------------------
// 宏定义
#define DIGIT_WIN_FONT DEFAULT_DIGIT_WIN_FONT                  // 弹窗字体
#define DIGIT_WIN_NUM_FONT DEFAULT_DIGIT_WIN_NUM_FONT          // 数字字体
#define DIGIT_WIN_STR_BUFF_SIZE DEFAULT_VAL_WIN_STR_BUFF_SIZE // 临时buff的大小
#define DIGIT_WIN_FONT_MARGIN DEFAULT_DIGIT_WIN_FONT_MARGIN    // 弹窗内元素到边框的间距
#define DIGIT_WIN_W(ui) MIN(DEFAULT_DIGIT_WIN_W, (ui)->fb.w - 8) // 弹窗宽度(屏幕窄时收窄)
#define DIGIT_WIN_NUM_S DEFAULT_DIGIT_WIN_NUM_S                // 每个数字的间距
#define DIGIT_WIN_V_S DEFAULT_DIGIT_WIN_V_S                    // 页面内元素间纵向的间距
#define DIGIT_WIN_BOX_R DEFAULT_DIGIT_WIN_BOX_R                // 弹窗指示器倒角
#define DIGIT_WIN_BOX_H DEFAULT_DIGIT_WIN_BOX_H                // 弹窗指示器在数字底部时的高度
#define DIGIT_WIN_R DEFAULT_DIGIT_WIN_R
#define DIGIT_WIN_H                                                                                 \
    (2 * DIGIT_WIN_FONT_MARGIN + 2 * GET_FNOT_H(DIGIT_WIN_NUM_FONT) + GET_FNOT_H(DIGIT_WIN_FONT) +    \
     2 * DIGIT_WIN_V_S + DIGIT_WIN_BOX_H) // 弹窗高度
#define DIGIT_WIN_Y(ui) (((ui)->fb.h - DIGIT_WIN_H) >> 1)
#define DIGIT_WIN_X(ui) (((ui)->fb.w - DIGIT_WIN_W(ui)) >> 1)
#define DIGIT_WIN_TXT_Y_OFS DIGIT_WIN_FONT_MARGIN // 文本y坐标相对边框的偏移
#define DIGIT_WIN_MMVAL_Y_OFS                                                                       \
    (DIGIT_WIN_TXT_Y_OFS + GET_FNOT_H(DIGIT_WIN_FONT) +                                              \
     DEFAULT_DIGIT_WIN_V_S) // 最大最小值y坐标相对边框的偏移
#define DIGIT_WIN_MMVAL_MID_LX(ui)                                                                      \
    (((ui)->fb.w / 2) - (GET_FNOT_W(DIGIT_WIN_NUM_FONT) >> 1)) // mmval中间间隔符左侧的横坐标
#define DIGIT_WIN_MMVAL_MID_RX(ui)                                                                      \
    (((ui)->fb.w / 2) + (GET_FNOT_W(DIGIT_WIN_NUM_FONT) >> 1)) // mmval中间间隔符左侧的横坐标
#define DIGIT_WIN_MMVAL_S DEFAULT_DIGIT_WIN_MMVAL_S // mmval和中间间隔符之间的间隔
#define DIGIT_WIN_MIN_W_MAX(ui)                                                                         \
    (DIGIT_WIN_MMVAL_MID_LX(ui) - DIGIT_WIN_MMVAL_S -                                                    \
     (DIGIT_WIN_X(ui) + DIGIT_WIN_FONT_MARGIN)) // 最小值显示的最大宽度
#define DIGIT_WIN_MAX_W_MAX(ui)                                                                         \
    ((DIGIT_WIN_X(ui) + DIGIT_WIN_W(ui) - DIGIT_WIN_FONT_MARGIN) -                                            \
     (DIGIT_WIN_MMVAL_MID_RX(ui) + DIGIT_WIN_MMVAL_S)) // 最大值显示的最大宽度
#define DIGIT_WIN_NUM_Y_OFS                                                                         \
    (DIGIT_WIN_MMVAL_Y_OFS + GET_FNOT_H(DIGIT_WIN_NUM_FONT) +                                        \
     DEFAULT_DIGIT_WIN_V_S) // 最大最小值y坐标相对边框的偏移
static int digit_pitch(void) {
    return GET_FNOT_W(DIGIT_WIN_NUM_FONT) + DIGIT_WIN_NUM_S;
}

static unsigned digit_last_position(const tm_digit_popup* popup) {
    return popup->min < 0 && popup->max > 0 ? popup->digits : popup->digits - 1;
}

static int digit_character(const tm_digit_popup* popup) {
    if (popup->selected_digit == popup->digits) return 0;
    return popup->digits - 1 - popup->selected_digit + (popup->min < 0) +
           (popup->selected_digit < popup->dec_num);
}

static void digit_refresh_layout(tm_digit_popup* popup) {
    int64_t magnitude = MAX(-(int64_t)popup->min, (int64_t)popup->max);
    unsigned digits = 1;
    for (; magnitude >= 10; magnitude /= 10) ++digits;
    popup->digits = MAX(digits, (unsigned)popup->dec_num + 1);
    popup->selected_digit = MIN(popup->selected_digit, digit_last_position(popup));
    unsigned characters = popup->digits + (popup->min < 0) + (popup->dec_num != TM_DECIMALS_0);
    popup->vars.num_w_temp = characters * digit_pitch() - DIGIT_WIN_NUM_S;
}

static int digit_origin(const tm_digit_popup* popup) {
    tm_ui* ui = popup->page.ui;
    int width = popup->vars.num_w_temp;
    int x = (ui->fb.w - width) / 2;
    int left = DIGIT_WIN_X(ui) + DIGIT_WIN_FONT_MARGIN;
    int right = DIGIT_WIN_X(ui) + DIGIT_WIN_W(ui) - DIGIT_WIN_FONT_MARGIN;
    if (width <= right - left) return x;

    int selected = digit_character(popup) * digit_pitch();
    x = MAX(x, left - selected);
    x = MIN(x, right - GET_FNOT_W(DIGIT_WIN_NUM_FONT) - selected);
    return MAX(right - width, MIN(x, left));
}

static void digit_popup_draw(tm_digit_popup* spw) {
    tm_ui* ui = spw->page.ui;
    char temp_str_buff[DIGIT_WIN_STR_BUFF_SIZE] = {0};
    // 弹窗外框
    tm_canvas_draw_rbox_empty(&(ui->w_all), DIGIT_WIN_X(ui), spw->vars.win_y.pos_cur,
                               DIGIT_WIN_W(ui), DIGIT_WIN_H, tm_ui_radius(ui, DIGIT_WIN_R));
    // 提示文本跳过“% ”
    spw->vars.text_ss.canvas.h = GET_FNOT_H(DIGIT_WIN_FONT);
    spw->vars.text_ss.canvas.start_y =
        spw->vars.win_y.pos_cur + DIGIT_WIN_FONT_MARGIN;
    spw->vars.text_ss.canvas.w =
        MIN(tm_text_width(spw->text, DIGIT_WIN_FONT), DIGIT_WIN_W(ui) - 2 * DIGIT_WIN_FONT_MARGIN);
    spw->vars.text_ss.canvas.start_x =
        ((ui)->fb.w / 2) - (spw->vars.text_ss.canvas.w >> 1);
    spw->vars.text_ss.str = spw->text;
    tm_slide_str_draw(&(spw->vars.text_ss), 0, DIGIT_WIN_FONT, ui->time);
    // 绘制value range
    spw->vars.min_ss.canvas.h = GET_FNOT_H(DIGIT_WIN_NUM_FONT);
    spw->vars.min_ss.canvas.start_y =
        spw->vars.win_y.pos_cur + DIGIT_WIN_MMVAL_Y_OFS;
    tm_format_general(temp_str_buff, sizeof(temp_str_buff), spw->min, spw->dec_num);
    spw->vars.min_ss.str = temp_str_buff;
    spw->vars.min_ss.canvas.w =
        MIN(tm_text_width(temp_str_buff, DIGIT_WIN_NUM_FONT), DIGIT_WIN_MIN_W_MAX(ui));
    spw->vars.min_ss.canvas.start_x = DIGIT_WIN_MMVAL_MID_LX(ui) - DIGIT_WIN_MMVAL_S -
                                              spw->vars.min_ss.canvas.w; // 靠近中间放置
    tm_canvas_draw_char(&(ui->w_all), DIGIT_WIN_MMVAL_MID_LX(ui),
                           spw->vars.min_ss.canvas.start_y, DIGIT_WIN_NUM_FONT,
                           '~'); // 绘制最大最小值间的字符(居中)
    tm_slide_str_draw(&(spw->vars.min_ss), 0, DIGIT_WIN_NUM_FONT, ui->time);
    spw->vars.max_ss.canvas = spw->vars.min_ss.canvas;
    tm_format_general(temp_str_buff, sizeof(temp_str_buff), spw->max, spw->dec_num);
    spw->vars.max_ss.str = temp_str_buff;
    spw->vars.max_ss.canvas.w =
        MIN(tm_text_width(temp_str_buff, DIGIT_WIN_NUM_FONT), DIGIT_WIN_MAX_W_MAX(ui));
    spw->vars.max_ss.canvas.start_x =
        DIGIT_WIN_MMVAL_MID_RX(ui) + DIGIT_WIN_MMVAL_S; // 靠近中间放置
    tm_slide_str_draw(&(spw->vars.max_ss), 0, DIGIT_WIN_NUM_FONT, ui->time);
    int left = DIGIT_WIN_X(ui) + DIGIT_WIN_FONT_MARGIN;
    tm_canvas number = {.fb = &ui->fb, .start_x = left,
                        .start_y = spw->vars.win_y.pos_cur + DIGIT_WIN_NUM_Y_OFS,
                        .w = DIGIT_WIN_W(ui) - 2 * DIGIT_WIN_FONT_MARGIN,
                        .h = GET_FNOT_H(DIGIT_WIN_NUM_FONT)};
    int x = digit_origin(spw) - left;
    if (spw->min < 0) {
        tm_canvas_draw_char(&number, x, 0, DIGIT_WIN_NUM_FONT, spw->val < 0 ? '-' : '+');
        x += digit_pitch();
    }
    uint32_t magnitude = spw->val < 0 ? (uint32_t)(-(int64_t)spw->val) : (uint32_t)spw->val;
    for (unsigned i = spw->digits; i > 0; --i) {
        temp_str_buff[i - 1] = '0' + magnitude % 10;
        magnitude /= 10;
    }
    for (unsigned i = 0; i < spw->digits; ++i) {
        if (spw->dec_num && spw->digits - i == (unsigned)spw->dec_num) {
            tm_canvas_draw_char(&number, x, 0, DIGIT_WIN_NUM_FONT, '.');
            x += digit_pitch();
        }
        tm_canvas_draw_char(&number, x, 0, DIGIT_WIN_NUM_FONT, temp_str_buff[i]);
        x += digit_pitch();
    }
}

bool tm_digit_popup_in(tm_page_addr page_addr) {
    tm_digit_popup* self = (tm_digit_popup*)page_addr;
    tm_ui* ui = self->page.ui;
    bool ret = false;
    // 窗口y坐标运动
    tm_animation(&self->vars.win_y, tm_ui_anim_ms(ui, TM_ANI_POPUP), ui->time,
                     &(ui->anim_is_finish));
    // 绘制白色背景
    tm_fb_set_color(&ui->fb, TM_PEN_BLACK);
    tm_canvas_draw_rbox(&(ui->w_all), DIGIT_WIN_X(ui), self->vars.win_y.pos_cur,
                          DIGIT_WIN_W(ui), DIGIT_WIN_H, tm_ui_radius(ui, DIGIT_WIN_R)); // 清空出白色背景
    tm_fb_set_color(&ui->fb, TM_PEN_WHITE);
    digit_popup_draw(self);
    if (self->vars.win_y.pos_cur == self->vars.win_y.pos_tgt)
        ret = true;
    return ret;
}
void tm_digit_popup_in_init(tm_page_addr page_addr) {
    tm_digit_popup* self = (tm_digit_popup*)page_addr;
    tm_ui* ui = self->page.ui;
    self->vars.win_y.pos_tgt = DIGIT_WIN_Y(ui);
    self->vars.win_y.pos_cur = -1 * self->vars.win_y.pos_tgt;
    // self->vars.win_y.pos_tgt = DIGIT_WIN_Y(ui);
    // self->vars.win_y.pos_cur = -1*((ui)->fb.h>>1);
    // 因为digit移动幅度比较小，下降动画不明显，换成一个远一点的起始位置，还是不明显其实🤣
    if (self->auto_get_bg_opt) {
        self->bg_opt = tm_menu_selected(self->page.last_page);
        if (NULL != self->bg_opt) {
            if (NULL != self->bg_opt->text)
                self->text = self->bg_opt->text; // 取出选中项文本
            self->val = self->bg_opt->val;             // 获取背景页面选中项的值
            self->dec_num = self->bg_opt->decimals; // 获取选中项的定点位数
            if (self->val > self->max) {
                self->val = self->max;
                TM_LOG_I("auto get val gt max");
            }
            if (self->val < self->min) {
                self->val = self->min;
                TM_LOG_I("auto get val lt min");
            }
        }
    } else { // 如果没有使能自动获取，且自己还没有设置的话
        if (NULL == self->text)
            self->text = TM_POPUP_TEXT_DEFAULT;
    }
    digit_refresh_layout(self);
    self->editing = false; // 一开始进入默认什么都没有选中
    self->vars.text_ss.slide_mode = ui->params.slide_mode;
    self->vars.min_ss.slide_mode = ui->params.slide_mode;
    self->vars.max_ss.slide_mode = ui->params.slide_mode;
    tm_slide_str_reset(&(self->vars.text_ss));
    tm_slide_str_reset(&(self->vars.min_ss));
    tm_slide_str_reset(&(self->vars.max_ss));
    ui->win_bg_blur = ui->params.winbgblur_param[TM_POPUP_BLUR_DIGIT];
}
void tm_digit_popup_show(tm_page_addr page_addr) {
    tm_digit_popup* self = (tm_digit_popup*)page_addr;
    tm_ui* ui = self->page.ui;
    tm_page* bg = (tm_page*)(((tm_page*)page_addr)->last_page);
    tm_page_show(bg); // 先绘制背景
    tm_fb_set_color(&ui->fb, TM_PEN_BLACK);
    tm_fb_blur(&ui->fb, ui->win_bg_blur); // 背景虚化
    tm_canvas_draw_rbox(&(ui->w_all), DIGIT_WIN_X(ui), self->vars.win_y.pos_cur,
                          DIGIT_WIN_W(ui), DIGIT_WIN_H, tm_ui_radius(ui, DIGIT_WIN_R)); // 清空出白色背景
    tm_fb_set_color(&ui->fb, TM_PEN_WHITE);
    digit_popup_draw(self);
    if (ui->anim_is_finish) { // anim结束，且单次滚动没有完成就使能滚动
        if (!self->vars.text_ss.slide_is_finish)
            self->vars.text_ss.slide_enable = true;
        if (!self->vars.min_ss.slide_is_finish)
            self->vars.min_ss.slide_enable = true;
        if (!self->vars.max_ss.slide_is_finish)
            self->vars.max_ss.slide_enable = true;
    }
    // 记录这个页面中所有slide动画的结果&&(同时处理背景中的slide动画)
    ui->slide_is_finish =
        ui->slide_is_finish && !(self->vars.text_ss.slide_enable) &&
        !(self->vars.max_ss.slide_enable) && !(self->vars.min_ss.slide_enable);
}
bool tm_digit_popup_react(tm_page_addr page_addr) {
    tm_digit_popup* self = (tm_digit_popup*)page_addr;
    tm_ui* ui = self->page.ui;
    tm_msg msg = tm_msg_que_read(&(ui->msg_queue));
    bool ret = false;
    if (self->page.auto_input) {
        switch (msg) {
        case TM_MSG_PREV: // 单轴：点击切换选位/改值
        case TM_MSG_NEXT:
            if (self->editing)
                tm_digit_popup_change_digit(self, msg == TM_MSG_NEXT ? 1 : -1);
            else
                tm_digit_popup_move_digit(self, msg == TM_MSG_NEXT);
            break;
        case TM_MSG_LEFT: // 方向键：左右选位，上下直接改值
        case TM_MSG_RIGHT:
            tm_digit_popup_move_digit(self, msg == TM_MSG_RIGHT);
            break;
        case TM_MSG_UP:
        case TM_MSG_DOWN:
            self->editing = true;
            tm_digit_popup_change_digit(self, msg == TM_MSG_UP ? 1 : -1);
            break;
        case TM_MSG_CLICK:
            tm_digit_popup_toggle_editing(self);
            break;
        case TM_MSG_RETURN:
            if (self->auto_set_bg_opt) {
                tm_option* opt = tm_menu_selected(self->page.last_page);
                if (NULL != opt)
                    opt->val = self->val;
            }
            tm_page_return(page_addr);
            self->vars.win_y.pos_tgt = -DIGIT_WIN_H;
            ret = true;
            break;
        default:
            break;
        }
        if (TM_MSG_NONE != msg && NULL != self->page.cb)
            self->page.cb(&(self->page), msg); // 任何输入的有效信息都会调用回调函数
    } else {
        if (TM_MSG_NONE != msg && NULL != self->page.cb) { // 任何输入的有效信息都会调用回调函数
            ret = self->page.cb(&(self->page), msg);
            if (ret) { // 如果回调函数返回true的话,表示退出这个页面
                tm_page_return(page_addr);
                self->vars.win_y.pos_tgt = -DIGIT_WIN_H;
            }
        }
    }
    return ret;
}
void tm_digit_popup_indicator_ctrl(tm_page_addr page_addr) {
    tm_digit_popup* self = (tm_digit_popup*)page_addr;
    tm_ui* ui = self->page.ui;
    ui->indicator.w.pos_tgt = digit_pitch();
    ui->indicator.x.pos_tgt = digit_origin(self) + digit_character(self) * digit_pitch()
                              - DIGIT_WIN_NUM_S / 2;
    if (self->editing) {
        ui->indicator.y.pos_tgt = DIGIT_WIN_Y(ui) + DIGIT_WIN_NUM_Y_OFS - (DIGIT_WIN_V_S >> 1);
        ui->indicator.h.pos_tgt =
            GET_FNOT_H(DIGIT_WIN_NUM_FONT) + DIGIT_WIN_BOX_H + (DIGIT_WIN_V_S >> 1);
    } else {
        ui->indicator.y.pos_tgt =
            DIGIT_WIN_Y(ui) + DIGIT_WIN_NUM_Y_OFS + GET_FNOT_H(DIGIT_WIN_NUM_FONT);
        ui->indicator.h.pos_tgt = DIGIT_WIN_BOX_H;
    }
    tm_fb_set_color(&ui->fb, 2); // 反色绘制
    tm_canvas_draw_rbox(&(ui->w_all), ui->indicator.x.pos_cur,
                          ui->indicator.y.pos_cur, ui->indicator.w.pos_cur,
                          ui->indicator.h.pos_cur, tm_ui_radius(ui, DIGIT_WIN_BOX_R));
    tm_fb_set_color(&ui->fb, 1); // 实色绘制
}

void tm_digit_popup_set_min_max_decimals(tm_digit_popup* spw, int32_t min, int32_t max,
                                           tm_decimals decnum) {
    if (TM_PAGE_DIGIT_POPUP != tm_page_type_of(spw)) {
        TM_LOG_W("Don't set other type page with min max decimals!");
        return;
    }
    spw->min = MIN(min, max);
    spw->max = MAX(min, max);
    spw->dec_num = decnum;
    spw->val = MAX(spw->min, MIN(spw->val, spw->max));
    digit_refresh_layout(spw);
    spw->page.ui->is_motionless = false;
}
static const tm_page_methods tm_digit_popup_methods = {
    .in = tm_digit_popup_in,
    .in_para_init = tm_digit_popup_in_init,
    .show = tm_digit_popup_show,
    .react = tm_digit_popup_react,
    .indicator_ctrl = tm_digit_popup_indicator_ctrl,
    .scrollbar_ctrl = tm_func_do_nothing,
};

void tm_digit_popup_init(
    tm_digit_popup* spw,
    tm_ui* ui,     // 微调数值弹窗对象指针
    const char* text,       // 显示的文本内容(如果下面两个使能，这个无效)
    int32_t init_val, // 微调数值弹窗结果的初始值(如果下面两个使能，这个无效)
    tm_decimals dec_num, // 微调数值弹窗的定点位数(如果下面两个使能，这个无效)
    int32_t min,        // 弹窗页面的最小值限制
    int32_t max,        // 弹窗页面的最大值限制
    bool auto_get_bg_opt, // 是否自动获取背景菜单页面中的文本
    bool auto_set_bg_opt, // 是否自动赋值背景菜单页面中的文本
    tm_page_cb cb) {
    if (DIGIT_WIN_H > ui->fb.h)
        TM_LOG_W("The digit popup is taller than the framebuffer");
    spw->page.page_type = TM_PAGE_DIGIT_POPUP;
    tm_page_init(spw, ui, cb);
    memset(&spw->vars, 0, sizeof(spw->vars));
    spw->vars.text_ss.slide_mode = ui->params.slide_mode;
    spw->vars.min_ss.slide_mode = ui->params.slide_mode;
    spw->vars.max_ss.slide_mode = ui->params.slide_mode;
    spw->vars.text_ss.canvas.fb = &ui->fb;
    spw->vars.min_ss.canvas.fb = &ui->fb;
    spw->vars.max_ss.canvas.fb = &ui->fb;
    spw->auto_get_bg_opt = auto_get_bg_opt;
    spw->auto_set_bg_opt = auto_set_bg_opt;
    spw->text = text;
    spw->val = init_val;
    spw->selected_digit = 0;
    spw->editing = false;
    tm_digit_popup_set_min_max_decimals(spw, min, max, dec_num);
    spw->bg_opt = NULL;
    spw->page.methods = &tm_digit_popup_methods;
}

void tm_digit_popup_move_digit(tm_digit_popup* spw, bool right) {
    if (right) { // 右移
        if (spw->selected_digit > 0)
            spw->selected_digit--;
    } else { // 左移
        if (spw->selected_digit < digit_last_position(spw))
            spw->selected_digit++;
    }
}
void tm_digit_popup_toggle_editing(tm_digit_popup* spw) {
    spw->editing = !spw->editing;
}

bool tm_digit_popup_change_digit(tm_digit_popup* spw, int32_t direction) {
    if (!spw->editing) return false;
    int64_t value = spw->val;
    if (spw->selected_digit == spw->digits) {
        value = -value;
    } else {
        int64_t step = direction;
        for (unsigned i = 0; i < spw->selected_digit; ++i) step *= 10;
        value += step;
    }
    if (value < spw->min || value > spw->max) return false;
    spw->val = (int32_t)value;
    return true;
}
