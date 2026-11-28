
// ÌìÆøÒ³Ãæ
#include "logic/page1.h"
#include "ui_res_image.h"
#include "ui_page.h"
#include "AI_module.h"
#include "app_msg.h"
#define PAGE_CURRENT 1
static char tem[4];
static int last_weather_code = -1;   /* ÉÏ´ÎÏÔÊ¾µÄÌìÆøÂë»º´æ */
static int last_temperature = 0;     /* ÉÏ´ÎÏÔÊ¾µÄÎÂ¶È»º´æ */
extern uint8_t g_touch_move;
int get_weather_ui(uint8_t code);
void change_weather(void);
void ui_page1_on_page_open(uint8_t page) {
    change_weather();
//	label_set_text(UI_WIDGET_PAGE1_Label1,"ÌìÆø");
}
/**
 * @brief ?¡§?¡À?¡Â???¡Â????
 * @param millisecond   ?¡§?¡À?¡Â?????????? ms
 * @param count  ????????
 */
void ui_page1_on_timer(uint32_t millisecond, uint32_t count) {
    /* AI_Task ÍÆËÍµÄÌìÆøÊý¾Ý(¾­ÏûÏ¢¶ÓÁÐÖµ¿½±´£¬ÎÞÔà¶Á)ÓëÉÏ´ÎÏÔÊ¾²»Í¬Ê±×Ô¶¯Ë¢ÐÂ */
    SeniverseData_t weather;
    app_msg_get_weather(&weather);
    if (weather.weather_code != last_weather_code ||
        weather.temperature != last_temperature) {
        gui_context_open_page(UI_PAGE_PAGE1);
    }
}
/**
 * @brief ¡ã??????¡Â???????¡Â????
 * @param button   ¡ã???????????
 * @param type     ?????????¨¤??
 */
void ui_page1_on_button_touch_event(button_t *button, touch_type_e type) {
    if (button == UI_WIDGET_PAGE1_Button1)
    {
            /* »¬¶¯ÊÖÊÆÇÐ»»Ò³Ãæ */
        if (g_touch_move == 3) {         /* GESTURE_MOVE_LEFT ¡ú ×ó»¬µ½ page2 */
            app_msg_t msg = { .type = APP_MSG_SWIPE_LEFT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
        else if (g_touch_move == 4) {     /* GESTURE_MOVE_RIGHT ¡ú ÓÒ»¬µ½Ö÷Ò³ */
            app_msg_t msg = { .type = APP_MSG_SWIPE_RIGHT };
            app_msg_send(&msg);
            g_touch_move = 0;
            return;
        }
    }
}
/**
 * @brief ?????????¡Â????
 * @param progress  ??????????????
 * @param val       ??????
 */
void ui_page1_on_progress_changed(progress_t *progress, uint16_t val) {
}
/**
 * @brief ??????¡¤??¨¢?????¡Â????
 * @param animation  ????????????
 */
void ui_page1_on_animation_play_end(animation_t *animation) {
}

int get_weather_ui(uint8_t code)
{
    switch (code)
    {
    case 0:
        return UI_RES_IMAGE_WEATHER_SUNNY; /* Çç£¨¹úÄÚ°×Ìì£© */
    case 1:
        return UI_RES_IMAGE_WEATHER_SUNNY; /* Çç£¨¹úÄÚÒ¹Íí£© */
    case 2:
        return UI_RES_IMAGE_WEATHER_SUNNY; /* Çç£¨¹úÍâ°×Ìì£© */
    case 3:
        return UI_RES_IMAGE_WEATHER_SUNNY; /* Çç£¨¹úÍâÒ¹Íí£© */
    case 4:
        return UI_RES_IMAGE_WEATHER_CLOUDY; /* ¶àÔÆ */                                                 
    case 5:
        return UI_RES_IMAGE_WEATHER_CLOUDY; /* Çç¼ä¶àÔÆ */
    case 6:
        return UI_RES_IMAGE_WEATHER_CLOUDY; /* Çç¼ä¶àÔÆ */
    case 7:
        return UI_RES_IMAGE_WEATHER_CLOUDY; /* ´ó²¿¶àÔÆ */
    case 8:
        return UI_RES_IMAGE_WEATHER_CLOUDY; /* ´ó²¿¶àÔÆ */
    case 9:
        return UI_RES_IMAGE_WEATHER_OVERCAST; /* Òõ */
    case 10:
        return UI_RES_IMAGE_WEATHER_SHOWER; /* ÕóÓê */
    case 11:
        return UI_RES_IMAGE_WEATHER_THUNDERSHOWER; /* À×ÕóÓê */
    case 12:
        return UI_RES_IMAGE_WEATHER_THUNDERHAIL; /* À×ÕóÓê°éÓÐ±ù±¢ */
    case 13:
        return UI_RES_IMAGE_WEATHER_LIGHTRAIN; /* Ð¡Óê */
    case 14:
        return UI_RES_IMAGE_WEATHER_MODERATERAIN; /* ÖÐÓê */
    case 15:
        return UI_RES_IMAGE_WEATHER_HEAVYRAIN; /* ´óÓê */
    case 16:
        return UI_RES_IMAGE_WEATHER_STORM; /* ±©Óê */
    case 17:
        return UI_RES_IMAGE_WEATHER_HEAVYSTORM; /* ´ó±©Óê */
    case 18:
        return UI_RES_IMAGE_WEATHER_SNOWSTORM; /* ÌØ´ó±©Óê */
    case 19:
        return UI_RES_IMAGE_WEATHER_ICERAIN; /* ¶³Óê */
    case 20:
        return UI_RES_IMAGE_WEATHER_SLEET; /* Óê¼ÐÑ© */
    case 21:
        return UI_RES_IMAGE_WEATHER_SNOWFLURRY; /* ÕóÑ© */
    case 22:
        return UI_RES_IMAGE_WEATHER_LIGHTSNOW; /* Ð¡Ñ© */
    case 23:
        return UI_RES_IMAGE_WEATHER_MODERATESNOW; /* ÖÐÑ© */
    case 24:
        return UI_RES_IMAGE_WEATHER_HEAVYSNOW; /* ´óÑ© */
    case 25:
        return UI_RES_IMAGE_WEATHER_SNOWSTORM; /* ±©Ñ© */
    case 26:
        return UI_RES_IMAGE_WEATHER_DUSTSTORM; /* ¸¡³¾ */
    case 27:
        return UI_RES_IMAGE_WEATHER_DUSTSTORM; /* ÑïÉ³ */
    case 28:
        return UI_RES_IMAGE_WEATHER_DUSTSTORM; /* É³³¾±© */
    case 29:
        return UI_RES_IMAGE_WEATHER_DUSTSTORM; /* Ç¿É³³¾±© */
    case 30:
        return UI_RES_IMAGE_WEATHER_FOGGY; /* Îí */
    case 31:
        return UI_RES_IMAGE_WEATHER_HAZE; /* ö² */
    case 32:
        return UI_RES_IMAGE_WEATHER_HAZE; /* ·ç */
    case 33:
        return UI_RES_IMAGE_WEATHER_HAZE; /* ´ó·ç */
    case 34:
        return UI_RES_IMAGE_WEATHER_HAZE; /* ì«·ç */
    case 35:
        return UI_RES_IMAGE_WEATHER_HAZE; /* ÈÈ´ø·ç±© */
    case 36:
        return UI_RES_IMAGE_WEATHER_HAZE; /* Áú¾í·ç */
    default:
        return -1; /* Î´Öª */
    }
}

void change_weather(void)
{
    SeniverseData_t weather;
    app_msg_get_weather(&weather);

    widget_t *img_widget = (widget_t*)UI_WIDGET_PAGE1_Image2;
    img_widget->pos = (rect_t){60,25,120,120};
    int img_id = get_weather_ui(weather.weather_code);
    if (img_id != -1) {
        widget_set_bg_img(img_widget, img_id);
        widget_invalidate(img_widget, NULL);
        snprintf(tem, sizeof(tem), "%d", weather.temperature);
        imagetext_set_text(UI_WIDGET_PAGE1_ArtText1, tem);
        // /* ¼ÇÂ¼±¾´ÎÏÔÊ¾µÄÊý¾Ý£¬¹©¶¨Ê±Æ÷¶Ô±È¼ì²â¸üÐÂ */
        last_weather_code = weather.weather_code;
        last_temperature = weather.temperature;
    }
}
