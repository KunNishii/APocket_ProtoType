#include <Keyboard.h>
#include <Mouse.h>

//MouseWheel
const int Encoder_switch = 11;
const int Encoder_phase_A = 2;
const int Encoder_phase_B = 3;

volatile int Encoder_pos = 0;
volatile uint8_t AB_prev = 0;
static int count_now = 0;

const char Key_Encoder_switch = MOUSE_LEFT;

//JoyStick
const int Joystick_switch = 10;
const int Joystick_x_Axis = A1;
const int Joystick_y_Axis = A0;

int range = 25;             //XY軸動作範囲
int center = range / 2;     //JoyStick中心位置
int threshold = range /4;   //JoyStickデッドゾーン

const char Key_Joystick_switch = MOUSE_LEFT;

//keyMap
const char Key1 = KEY_RETURN;
const char Key2 = ' ';
const char Key3 = KEY_RIGHT_ARROW;
const char Key4 = KEY_LEFT_ARROW;
const char Key5 = KEY_DOWN_ARROW;
const char Key6 = KEY_UP_ARROW;
const char Key7 = KEY_KP_0;
const char Key8 = MOUSE_LEFT;
const char Key9 = MOUSE_RIGHT;

const int rowNum = 3;
const int colNum = 3;

const int KEYIN[rowNum] = { 4, 5, 6 };
const int KEYOUT[colNum] = { 7, 8, 9 };

unsigned long previousMillis = 0;
const long interval = 30;
int columnNum = 0;
int sw[rowNum][colNum] = { 0 };

const byte keyMap[rowNum][colNum]  = {
  { Key1, Key2, Key3 },
  { Key4, Key5, Key6 },
  { Key7, Key8, Key9 }
};

void Encoder();
void readAxis();

void setup() {
  int i,j;

  //エンコーダ信号入力:A/B
  pinMode(Encoder_switch, INPUT_PULLUP);
  pinMode(Encoder_phase_A, INPUT_PULLUP);
  pinMode(Encoder_phase_B, INPUT_PULLUP);

  //JoyStick信号入力:X/Y,Switch
  pinMode(Joystick_switch, INPUT_PULLUP);
  pinMode(Joystick_x_Axis, INPUT);
  pinMode(Joystick_y_Axis, INPUT);

  //ロータリーエンコーダ入力
  attachInterrupt(digitalPinToInterrupt(Encoder_phase_A),Encoder, CHANGE);
   // attachInterrupt(digitalPinToInterrupt(Encoder_phase_B),Encoder, CHANGE);
    
  //Key Input
  for( i = 0; i < rowNum; i++){
    pinMode(KEYIN[i],INPUT);
    pinMode(KEYOUT[i],OUTPUT);
    digitalWrite(KEYOUT[i],LOW);
  }
  Serial.begin(9600);
  Mouse.begin();
  Keyboard.begin();
}

void loop() {
  //Serial.println(Encoder_pos);

  //Encoder Setting
  if(Encoder_pos == 1){
    Mouse.move(0,0,1);
  }else if(Encoder_pos == -1){
    Mouse.move(0,0,-1);
  }
  Encoder_pos=0;

  //Encoder_switch Setting
  if(digitalRead(Encoder_switch) == LOW){
    Keyboard.press(Key_Encoder_switch);
  }else if(digitalRead(Encoder_switch) == HIGH){
    Keyboard.release(Key_Encoder_switch);
  }

  //JoyStick Setting
  if(digitalRead(Joystick_switch) == LOW){
    Keyboard.press(Key_Joystick_switch);
  }else if(digitalRead(Joystick_switch) == HIGH){
    Keyboard.release(Key_Joystick_switch);
  }

  //Mouse.move(readAxis(Joystick_x_Axis), (-1*readAxis(Joystick_y_Axis)),0);

  //KeyBoard
  unsigned long currentMillis = millis();

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    digitalWrite(KEYOUT[columnNum], HIGH);

    for (int rowNum = 0; rowNum < 3; rowNum++) {
      int readValue = digitalRead(KEYIN[rowNum]);
      if (readValue != sw[columnNum][rowNum] && readValue == HIGH) {
        Keyboard.press(keyMap[columnNum][rowNum]);
      }

      sw[columnNum][rowNum] = readValue;
      delay(10);
      Keyboard.releaseAll();
    }

    digitalWrite(KEYOUT[columnNum], LOW);
    columnNum++;
    columnNum %= 3;
  }
}

void Encoder(){
  uint8_t A=digitalRead(2);             //A相の信号を読み取る：読み取り値 0 or 1
  uint8_t B=digitalRead(3);             //B相の信号を読み取る：読み取り値 0 or 1
  

  uint8_t AB = (A << 1) | B;            //A相の読み値を1bit上位に、B相の読み値を下位に配置：2bitの2進数表現
  uint8_t ABAB = (AB_prev << 2) | AB;   //最新の読み値を下位2bitに配置、[4321]の順に配置

  if(ABAB == 0b1101 || ABAB == 0b0100 || ABAB == 0b0010 || ABAB == 0b1011 )   //正回転
  {
    Encoder_pos=1;
  }else if(ABAB == 0b1110 || ABAB == 0b0111 || ABAB == 0b0001 || ABAB == 0b1000 ) //逆回転
  {
    Encoder_pos=-1;
  }

  AB_prev=AB;       //現在のA相とB相の組み合わせ（2進数2bit）を保存しておく
}

int readAxis(int thisAxis){
  int reading = analogRead(thisAxis);            //値を読み出す
  reading = map(reading, 0, 1023, 0, range);     //ADCの値を実際の範囲に変換
  int distance = reading -center;               //正負の値に変換

  if(abs(distance) < threshold){
    distance = 0;                               //閾値以下なら、Joystickは中心位置にあるものとする：誤作動防止のデッドゾーン
  }

  return distance;
}
