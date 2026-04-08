#include <Adafruit_GFX.h>      // include Adafruit graphics library
#include <Adafruit_ILI9341.h>  // include Adafruit ILI9341 TFT library
#include <Wire.h>
// 寬 240 高 320
#define BLACK 0x0000
#define BLUE 0x001F
#define RED 0xF800
#define GREEN 0x07E0
#define CYAN 0x07FF
#define MAGENTA 0xF81F
#define YELLOW 0xFFE0
#define WHITE 0xFFFF
#define AH7 1665
#define AH5 1322
#define A7 833
#define A5 661
#define AL7 416
#define AL4 294
#define interrupt 2
const int tft_cs = 8;
const int tft_rst= 9;
const int tft_dc = 10;
volatile bool status = false;  //P1的按鍵狀態
volatile bool statusP2 = false;  //P2的按鍵狀態
bool timer_state = false;
int hits = 0; //目前雙方打擊成功的總次數
int m = 0;
int s = 0;
// initialize ILI9341 TFT library
Adafruit_ILI9341 tft = Adafruit_ILI9341(tft_cs, tft_dc, tft_rst);
void touch() { //ISR 中斷式偵測按鍵是否被按到
    status = true;
}
void detectLine() { //顯示偵測線於LCD上
    tft.drawFastHLine(81, 281, 81, BLUE);
    tft.drawFastHLine(81, 280, 81, BLUE);
    tft.drawFastHLine(81, 279, 81, BLUE);
    tft.drawFastHLine(81, 41, 81, RED);
    tft.drawFastHLine(81, 40, 81, RED);
    tft.drawFastHLine(81, 39, 81, RED);
}
void thickLineV(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color, uint16_t width) { //畫出較厚的"垂直"線段
    for (int i = 0; i < width; i++) {
        tft.drawLine(x1 + i, y1, x2 + i, y2, color);
    }
}
void initialLCD() { //初始化LCD螢幕，避免顯示錯誤
    tft.fillScreen(WHITE);
    thickLineV(79, 0, 79, 320, BLACK, 3);
    thickLineV(161, 0, 161, 320, BLACK, 3);
    detectLine();
}
class circle { //定義circle類別，視為遊戲的互動物件
public:
    bool down = false; //判定是否為反向降落，預設為"否"
    short place_y = 0; //圖形的垂直位置
    bool isTouched() { //判定圖形位置是否在判定線附近
        if (place_y >= 250 && place_y  <= 310 && !down) {
            return true;
        } else if(place_y >= 10 && place_y <= 70 && down) {
            return true;;
        } else {
            return false;
        }
    }
    void touchDisplay() { //針對物件與判定線的相對位置，產生不同的圖形、分數、燈光、以及音效（圖形必在判定線的"合格"判定範圍，且按鍵以按下）
        if (place_y >= 270 && place_y <= 290 && !down) { //圖形完全在判定線上，則顯示藍色滿圓
            hits += 2;
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, BLUE);
            detectLine();
            delay(50);
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, WHITE);
            detectLine();
            place_y = 0;
        } else if(!down) { //圖形大致在判定線上，則顯示綠色滿圓
            hits += 1;
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, GREEN);
            detectLine();
            delay(50);
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, WHITE);
            detectLine();
            place_y = 0;
        } else if (place_y >= 30 && place_y <= 50 && down) { //圖形完全在判定線上，且為反向，則顯示藍色滿圓
            hits += 2;
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, BLUE);
            detectLine();
            delay(50);
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, WHITE);
            detectLine();
            place_y = 0;
        } else if(down) { //圖形大致在判定線上，且為反向，則顯示綠色滿圓
            hits += 1;
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, GREEN);
            detectLine();
            delay(50);
            tft.fillRoundRect(82, place_y - 40, 79, 80, 40, WHITE);
            detectLine();
            place_y = 0;
        }
    }
    bool Display(int i) { //顯示圖形目前的位置，並根據按鍵狀態，做出不同的判斷。
        place_y = (down ? min(i, place_y + 320) : max(i, place_y)); //針對一次繪製兩個圖形，若按鍵按下，則必須先判定最下面的那一個
        tft.drawRoundRect(82, i - 40, 79, 80, 40, BLUE); //展示物件圖案
        detectLine();
        Serial.print("RIOY ");
        Serial.println(statusP2);
        if(statusP2&&down){
          if(!this->isTouched()) { //不在判定線附近，遊戲結束，顯示結束畫面，並初始化各項參數
              hits=0;
              Serial.print("place_y=");
              Serial.print(place_y);
              tft.drawRoundRect(82, place_y - 40, 79, 80, 40, WHITE);
              delay(2);
              gameOver(down);
          } else {//在判定線，則使用touchDisplay()做後續處理
              this->touchDisplay();
              detectLine();
          }          
            place_y = i; //將物件位置改為最上面的圖形位置
            statusP2 = false; //初始化按鍵狀態
            return true;  
          }else if(!statusP2&&down){
            if(place_y <= -40) { //圖形超出顯示範圍，且為反向，則遊戲結束，顯示結束畫面，並初始化各項參數
              hits=0;
              gameOver(down);
              return true;
            }
        }
        statusP2 = false;
        if(status&&!down) {
            if(!this->isTouched()) {  //不在判定線附近，遊戲結束，顯示結束畫面，並初始化各項參數
                hits=0;
                Serial.print("place_y=");
                Serial.print(place_y);
                tft.drawRoundRect(82, place_y - 40, 79, 80, 40, WHITE);
                delay(2);
                gameOver(down);
            } else {//在判定線，則使用touchDisplay()做後續處理
                this->touchDisplay();
                detectLine();
            }
            place_y = i; //將物件位置改為最上面的圖形位置
            status = false; //初始化按鍵狀態
            return true;
      }else if(!status&&!down){    
        if(place_y >= 360) { //圖形超出顯示範圍，且為正向，則遊戲結束，顯示結束畫面，並初始化各項參數
            hits=0;
            place_y = 0;
            gameOver(down);
            return true;
        }
      }
      return false;
    }
    void Clean(int i) { //清除物件圖案
        tft.drawRoundRect(82, i - 40, 79, 80, 40, WHITE);
        detectLine();
    }
};
void gameOver(bool player){ //展示結束畫面，根據player來決定對應的結束畫面
   tft.fillScreen(BLACK); 
   byte from = (player==true?0:5);
        for(int i = from; i < from + 5; i++) {
            tft.drawRect(34, 136, 167, 63, (from == 0 ? BLUE : RED));
            tft.setCursor(45,151);
            tft.setTextSize(5);
            (from==0?tft.print("P1WIN"):tft.print("P2WIN"));
            delay(200);
            tft.drawRect(33, 135, 169, 65, BLACK);
        }
        tft.fillRect(33, 135, 169, 65, BLACK);
        delay(300);   //↓顯示"閃爍"的效果
        for(int i = from; i < from + 5; i++) {
            tft.drawRect(34, 136, 167, 63, (from == 0 ? BLUE : RED));
            tft.setCursor(45,151);
            tft.setTextSize(5);
            (from==0?tft.print("P1WIN"):tft.print("P2WIN"));
        }
        delay(1000);
        hits = 0;
        status = false;
        statusP2 = false;
        initialLCD();
}
void setup() {
    Serial.begin(9600);
    tft.begin(); 
    randomSeed(millis());
    pinMode(interrupt, INPUT_PULLUP); //將按鍵設定為中斷式判定
    attachInterrupt(digitalPinToInterrupt(interrupt), touch, FALLING);
    Wire.begin(10); //I2C通訊協定，將此裝置設為slave
    Wire.onReceive(receiveEvent);    //運用receive  事件，來快速反應 master 傳輸的資料
    initialLCD();
}
void receiveEvent(int bytes){ //當master傳送資料給此設備時，將P2按鍵的狀態改為傳送的資料。
  statusP2 = 0; 
  while(Wire.available()){
    statusP2+=Wire.read();
  }
}
void loop() {
    while(1) { //重複產生circle物件
        circle cl;
        m = random(1,3); //決定不同物件降落方式
        s = 4+hits*0.5; //根據目前總成功打擊次數，決定降落速度
        if(hits>=32){
           s=20;
        }    
        int y = 0; //物件目前位置
        if(m == 1) { //一個圖形下降
            while(y <= 375) {
                bool c1 = cl.Display(y);
                if(c1) {
                    cl.Clean(y);
                    break;
                }
                cl.Clean(y);
                y += s;
            }
        } else if(m == 2) { //一個圖形上升
           cl.down = true;
            y = 360;
            while(y >= -60) {
                bool c1 = cl.Display(y);
                if(c1) {
                    cl.Clean(y);
                    break;
                }
                cl.Clean(y);
                y -= s;
            }
            cl.down = false;
            m = 1;
        }
    }
}