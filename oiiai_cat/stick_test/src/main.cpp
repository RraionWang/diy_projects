#include <M5Unified.h>
#include <SPIFFS.h>
#include "animation_frames_done.h"

// 原始帧大小
static const int FRAME_W = 60;
static const int FRAME_H = 60;

// 放大倍数
static const int SCALE = 2;

// 屏幕分辨率（M5StickC Plus 用 ）
// 如果是 M5StickC（80×160）请改成 80×160
const int SCREEN_W = 134;
const int SCREEN_H = 240;

// 根据倍数计算居中坐标
const int X = (SCREEN_W - FRAME_W * SCALE) / 2;
const int Y = (SCREEN_H - FRAME_H * SCALE) / 2;

// 当前帧索引
int frame_index = 0;

// ★★★ 放大后的图像缓存（RGB565）★★★
// 大小 = (FRAME_W * SCALE) * (FRAME_H * SCALE)
uint16_t scaled_buf[FRAME_W * SCALE * FRAME_H * SCALE];

// ★★★ WAV 缓冲区（保持常驻，不要 free）★★★
uint8_t *wav_buf = nullptr;
size_t wav_size = 0;


// 最近邻 2x 放大算法
void scale2x(const uint16_t* src, int w, int h, uint16_t* dst)
{
    int dst_w = w * 2;

    for (int y = 0; y < h; y++)
    {
        for (int x = 0; x < w; x++)
        {
            uint16_t pixel = src[y * w + x];

            int dx = x * 2;
            int dy = y * 2;

            dst[(dy)     * dst_w + dx]     = pixel;
            dst[(dy)     * dst_w + dx + 1] = pixel;
            dst[(dy + 1) * dst_w + dx]     = pixel;
            dst[(dy + 1) * dst_w + dx + 1] = pixel;
        }
    }
}


// 加载 SPIFFS 中的 WAV
void load_wav() {
    File f = SPIFFS.open("/oii.wav", "r");
    if (!f) {
        M5.Lcd.println("no wav");
        return;
    }

    wav_size = f.size();
    wav_buf = (uint8_t*)malloc(wav_size);

    if (!wav_buf) {
        M5.Lcd.println("malloc failed");
        f.close();
        return;
    }

    f.read(wav_buf, wav_size);
    f.close();

    M5.Lcd.println("wav loaded OK");
}


// 播放 WAV
void play_wav() {
    if (!wav_buf) return;
    M5.Speaker.playWav(wav_buf, wav_size, 1, -1, true);
}


void setup() {
    auto cfg = M5.config();

       cfg.internal_spk = true;         // ★ 必须！
    cfg.external_spk = false;        // 不用外接喇叭
    cfg.internal_mic = false;

    M5.begin(cfg);

    
    M5.Lcd.setSwapBytes(true);

    // 初始化 SPIFFS
    if (!SPIFFS.begin(true)) {
        M5.Lcd.println("SPIFFS Mount Failed");
    }

    // 喇叭初始化
    M5.Speaker.begin();
    M5.Speaker.setVolume(200);

    // 加载 WAV
    load_wav();

    M5.Lcd.fillScreen(TFT_BLACK);

       pinMode(G32,OUTPUT);
}



void loop() {
    M5.update();

    const int frame_count = sizeof(ANIMATION_FRAMES) / sizeof(ANIMATION_FRAMES[0]);

    // ★ 生成 2x 放大的图像
    scale2x(ANIMATION_FRAMES[frame_index], FRAME_W, FRAME_H, scaled_buf);

    // ★ 显示 2x 放大图像
    M5.Lcd.pushImage(
        X, Y,
        FRAME_W * SCALE,
        FRAME_H * SCALE,
        scaled_buf
    );

    // 按 A 键播放动画 + 音频
    if (M5.BtnA.isPressed()) {

        frame_index = (frame_index + 1) % frame_count;

        if (!M5.Speaker.isPlaying()) {
            play_wav();
            digitalWrite(G32,HIGH);
         
        }

        delay(30);
    }
    else {
        M5.Speaker.stop();
          digitalWrite(G32,LOW);
    }
}
