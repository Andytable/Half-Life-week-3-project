
#include <Arduino.h>
#include <Wire.h>
#include <driver/i2s_std.h>
#if !ARDUINO_USB_MODE
#include <USB.h>
#include <USBMIDI.h>
#endif

#define VoiceMax 7
#define StyleMax 21
#define SongMax 2
#define FuncMax 4
#define ChordSetMax 2
#define MBassSetMax 3
#define TempoStep 4


#define DrumVoice 7
#define UserVoice 6

#define VoiceMode 1
#define StyleMode 2
#define SongMode 3
#define FuncMode 4
#define MAcmpFunc 5
#define ChordSetFunc 6
#define StyleRecFunc 7
#define ChordLoopFunc 8

enum ControlPin {Key1 = 15, Key2 = 16, Key3 = 17, Key4 = 41};

const uint8_t keys[7] = {10, 11, 12, 13, 14, 21, 47};           
const uint8_t controls[5] = {Key1, Key2, Key3, Key4, 42};         
const uint8_t lamps[3] = {6, 7, 18};                              
constexpr gpio_num_t bclkPin = GPIO_NUM_1;
constexpr gpio_num_t lrclkPin = GPIO_NUM_2;
constexpr gpio_num_t dataPin = GPIO_NUM_48;
const int encoderA = 39;
const int encoderB = 40;
const int xPin = 4;
const int yPin = 5;
const int axisSignX = 1;
const int axisSignY = 1;                                          
const uint8_t oled = 0x3C;                                        

enum BeatLamp {LED1 = 1, LED2 = 2, LED3 = 4};

struct Contact
{
    bool raw;
    bool down;
    uint32_t changed;
};

uint8_t voice = 1;      
uint8_t knob = 1;      
uint8_t tsp = 5;
uint8_t sft = 3;
uint8_t oct = 1;
uint8_t sharp = 0;
uint8_t mode = 1;
uint8_t modeMenu = 0;
uint8_t style = 1;
uint16_t tempo = 120;
uint8_t curChord = 0;
uint8_t isPlaying = 0;
uint8_t track = 0;
uint8_t section = 0;
uint8_t arpVoice = 1;
uint8_t mAType = 1;
uint8_t mCNote = 1;
uint8_t noteStatus = 0;
uint8_t drumStatus = 0;
uint8_t sRecPart = 1;
uint8_t metronome = 1;
uint8_t chordSet = 1;
uint8_t chordPart = 1;
uint8_t mBassSet = 1;
uint8_t song = 1;
uint8_t songLoop = 0;
uint8_t minusOne = 0;
uint8_t func = 1;
uint8_t cLoopCur = 0;
uint8_t cLoopStatus = 0;
char recBuffer = 0;
char uSBeat = 1;
char uSBar = 2;
char cLoopBar = 8;

uint16_t vrX = 0;
uint16_t vrY = 0;


int centerX = 2048;
int centerY = 2048;
char screen[4][16];
char shown[4][16];
char serialScreen[4][16];
uint32_t lastMirror = 0;
uint32_t serialKeyOn = 0;
int serialKey = 0;
bool hasOLED = false;
bool busy = false;
bool stopLatched = false;
int lastMidi = -1;
int delta = 0;
int quadrature = 0;
int lastAB = 0;
unsigned long lastPaint = 0;
Contact keyState[7];
Contact buttonState[5];


const int transitions[16] = {0, -1, 1, 0, 1, 0, 0, -1, -1, 0, 0, 1, 0, 1, -1, 0};

#if !ARDUINO_USB_MODE
USBMIDI midi("JZC-S3 Keys");
#endif



void keyDown(char keyNum);
void keyUp(char keyNum);
void instrumentTick();
void beginPanel();
void servicePanel();
bool pressed(int pin);
void Delay_ms(int duration);
void ledOn(unsigned mask);
void ledOff(unsigned mask);
int Encoder_Get();
void Encoder_Clear();
int Encoder_Var(int value, int step, int low, int high, int wrapLow, int wrapHigh);
int Key_Var_Plus(int value, int step, int limit, int next);
int JoyStick_GetX();
int JoyStick_GetY();
int JoyStick_GetSW();
void OLED_Clear();
void OLED_ShowString(int row, int col, const char* text);
void OLED_ShowNum(int row, int col, int value, int width);
void OLED_ShowSignedNum(int row, int col, int value, int width);
void stopVoice(int channel);
void startVoice(int hz, int percent, int channel);
void playTimedVoice(int hz, int ms, int percent, int channel);
void playDrum(uint16_t type);
void playDrumOnChannel(uint16_t type, uint8_t channel);
void liveMidi(int hz);
void midiDrum(int drum, bool on);
void sendCommands(const uint8_t *bytes, size_t count);
void paint();
int axis(int pin, int middle, int sign);
void lampWrite(unsigned mask, int value);
bool checkKey(int i, uint32_t now);
bool checkButton(int i, uint32_t now);
void samplePanel();


int chord(char number);
void showChord(char line, char num);
void chordChange();
void chordLooper(char i, char beat, char line, char num);
void beatLED(char i, char beat, char is2Bar);
void introPlay(char introDrums[], char introCymbals[], char beat);
void endingPlay();
void acmpPlay(char arp[], char drums[], char cymbals[], char fillDrums[], char fillCymbals[], int number, char beat);
void chordRec(char i, char beat);
void cLoopRec(char isRec);
void acmpClr();
void acmpRec();
void acmp(char style);
int melodyFreq(int8_t note);
void songPlay(int8_t melody[], int8_t acmp[], char drums[], int number, char beat);
void songStart(char song);
int mBass();
void manualAcmp();
void setChord();


const uint8_t OLED_F8x16[][16] =
{
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0xF8, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x33, 0x30, 0x00, 0x00, 0x00},
    {0x00, 0x10, 0x0C, 0x06, 0x10, 0x0C, 0x06, 0x00,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x40, 0xC0, 0x78, 0x40, 0xC0, 0x78, 0x40, 0x00,
     0x04, 0x3F, 0x04, 0x04, 0x3F, 0x04, 0x04, 0x00},
    {0x00, 0x70, 0x88, 0xFC, 0x08, 0x30, 0x00, 0x00,
     0x00, 0x18, 0x20, 0xFF, 0x21, 0x1E, 0x00, 0x00},
    {0xF0, 0x08, 0xF0, 0x00, 0xE0, 0x18, 0x00, 0x00,
     0x00, 0x21, 0x1C, 0x03, 0x1E, 0x21, 0x1E, 0x00},
    {0x00, 0xF0, 0x08, 0x88, 0x70, 0x00, 0x00, 0x00,
     0x1E, 0x21, 0x23, 0x24, 0x19, 0x27, 0x21, 0x10},
    {0x10, 0x16, 0x0E, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0xE0, 0x18, 0x04, 0x02, 0x00,
     0x00, 0x00, 0x00, 0x07, 0x18, 0x20, 0x40, 0x00},
    {0x00, 0x02, 0x04, 0x18, 0xE0, 0x00, 0x00, 0x00,
     0x00, 0x40, 0x20, 0x18, 0x07, 0x00, 0x00, 0x00},
    {0x40, 0x40, 0x80, 0xF0, 0x80, 0x40, 0x40, 0x00,
     0x02, 0x02, 0x01, 0x0F, 0x01, 0x02, 0x02, 0x00},
    {0x00, 0x00, 0x00, 0xF0, 0x00, 0x00, 0x00, 0x00,
     0x01, 0x01, 0x01, 0x1F, 0x01, 0x01, 0x01, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x80, 0xB0, 0x70, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01, 0x01},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x30, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x80, 0x60, 0x18, 0x04,
     0x00, 0x60, 0x18, 0x06, 0x01, 0x00, 0x00, 0x00},
    {0x00, 0xE0, 0x10, 0x08, 0x08, 0x10, 0xE0, 0x00,
     0x00, 0x0F, 0x10, 0x20, 0x20, 0x10, 0x0F, 0x00},
    {0x00, 0x10, 0x10, 0xF8, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x20, 0x20, 0x3F, 0x20, 0x20, 0x00, 0x00},
    {0x00, 0x70, 0x08, 0x08, 0x08, 0x88, 0x70, 0x00,
     0x00, 0x30, 0x28, 0x24, 0x22, 0x21, 0x30, 0x00},
    {0x00, 0x30, 0x08, 0x88, 0x88, 0x48, 0x30, 0x00,
     0x00, 0x18, 0x20, 0x20, 0x20, 0x11, 0x0E, 0x00},
    {0x00, 0x00, 0xC0, 0x20, 0x10, 0xF8, 0x00, 0x00,
     0x00, 0x07, 0x04, 0x24, 0x24, 0x3F, 0x24, 0x00},
    {0x00, 0xF8, 0x08, 0x88, 0x88, 0x08, 0x08, 0x00,
     0x00, 0x19, 0x21, 0x20, 0x20, 0x11, 0x0E, 0x00},
    {0x00, 0xE0, 0x10, 0x88, 0x88, 0x18, 0x00, 0x00,
     0x00, 0x0F, 0x11, 0x20, 0x20, 0x11, 0x0E, 0x00},
    {0x00, 0x38, 0x08, 0x08, 0xC8, 0x38, 0x08, 0x00,
     0x00, 0x00, 0x00, 0x3F, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x70, 0x88, 0x08, 0x08, 0x88, 0x70, 0x00,
     0x00, 0x1C, 0x22, 0x21, 0x21, 0x22, 0x1C, 0x00},
    {0x00, 0xE0, 0x10, 0x08, 0x08, 0x10, 0xE0, 0x00,
     0x00, 0x00, 0x31, 0x22, 0x22, 0x11, 0x0F, 0x00},
    {0x00, 0x00, 0x00, 0xC0, 0xC0, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x30, 0x30, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x80, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x80, 0x60, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x80, 0x40, 0x20, 0x10, 0x08, 0x00,
     0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x20, 0x00},
    {0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x40, 0x00,
     0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x00},
    {0x00, 0x08, 0x10, 0x20, 0x40, 0x80, 0x00, 0x00,
     0x00, 0x20, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00},
    {0x00, 0x70, 0x48, 0x08, 0x08, 0x08, 0xF0, 0x00,
     0x00, 0x00, 0x00, 0x30, 0x36, 0x01, 0x00, 0x00},
    {0xC0, 0x30, 0xC8, 0x28, 0xE8, 0x10, 0xE0, 0x00,
     0x07, 0x18, 0x27, 0x24, 0x23, 0x14, 0x0B, 0x00},
    {0x00, 0x00, 0xC0, 0x38, 0xE0, 0x00, 0x00, 0x00,
     0x20, 0x3C, 0x23, 0x02, 0x02, 0x27, 0x38, 0x20},
    {0x08, 0xF8, 0x88, 0x88, 0x88, 0x70, 0x00, 0x00,
     0x20, 0x3F, 0x20, 0x20, 0x20, 0x11, 0x0E, 0x00},
    {0xC0, 0x30, 0x08, 0x08, 0x08, 0x08, 0x38, 0x00,
     0x07, 0x18, 0x20, 0x20, 0x20, 0x10, 0x08, 0x00},
    {0x08, 0xF8, 0x08, 0x08, 0x08, 0x10, 0xE0, 0x00,
     0x20, 0x3F, 0x20, 0x20, 0x20, 0x10, 0x0F, 0x00},
    {0x08, 0xF8, 0x88, 0x88, 0xE8, 0x08, 0x10, 0x00,
     0x20, 0x3F, 0x20, 0x20, 0x23, 0x20, 0x18, 0x00},
    {0x08, 0xF8, 0x88, 0x88, 0xE8, 0x08, 0x10, 0x00,
     0x20, 0x3F, 0x20, 0x00, 0x03, 0x00, 0x00, 0x00},
    {0xC0, 0x30, 0x08, 0x08, 0x08, 0x38, 0x00, 0x00,
     0x07, 0x18, 0x20, 0x20, 0x22, 0x1E, 0x02, 0x00},
    {0x08, 0xF8, 0x08, 0x00, 0x00, 0x08, 0xF8, 0x08,
     0x20, 0x3F, 0x21, 0x01, 0x01, 0x21, 0x3F, 0x20},
    {0x00, 0x08, 0x08, 0xF8, 0x08, 0x08, 0x00, 0x00,
     0x00, 0x20, 0x20, 0x3F, 0x20, 0x20, 0x00, 0x00},
    {0x00, 0x00, 0x08, 0x08, 0xF8, 0x08, 0x08, 0x00,
     0xC0, 0x80, 0x80, 0x80, 0x7F, 0x00, 0x00, 0x00},
    {0x08, 0xF8, 0x88, 0xC0, 0x28, 0x18, 0x08, 0x00,
     0x20, 0x3F, 0x20, 0x01, 0x26, 0x38, 0x20, 0x00},
    {0x08, 0xF8, 0x08, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x20, 0x3F, 0x20, 0x20, 0x20, 0x20, 0x30, 0x00},
    {0x08, 0xF8, 0xF8, 0x00, 0xF8, 0xF8, 0x08, 0x00,
     0x20, 0x3F, 0x00, 0x3F, 0x00, 0x3F, 0x20, 0x00},
    {0x08, 0xF8, 0x30, 0xC0, 0x00, 0x08, 0xF8, 0x08,
     0x20, 0x3F, 0x20, 0x00, 0x07, 0x18, 0x3F, 0x00},
    {0xE0, 0x10, 0x08, 0x08, 0x08, 0x10, 0xE0, 0x00,
     0x0F, 0x10, 0x20, 0x20, 0x20, 0x10, 0x0F, 0x00},
    {0x08, 0xF8, 0x08, 0x08, 0x08, 0x08, 0xF0, 0x00,
     0x20, 0x3F, 0x21, 0x01, 0x01, 0x01, 0x00, 0x00},
    {0xE0, 0x10, 0x08, 0x08, 0x08, 0x10, 0xE0, 0x00,
     0x0F, 0x18, 0x24, 0x24, 0x38, 0x50, 0x4F, 0x00},
    {0x08, 0xF8, 0x88, 0x88, 0x88, 0x88, 0x70, 0x00,
     0x20, 0x3F, 0x20, 0x00, 0x03, 0x0C, 0x30, 0x20},
    {0x00, 0x70, 0x88, 0x08, 0x08, 0x08, 0x38, 0x00,
     0x00, 0x38, 0x20, 0x21, 0x21, 0x22, 0x1C, 0x00},
    {0x18, 0x08, 0x08, 0xF8, 0x08, 0x08, 0x18, 0x00,
     0x00, 0x00, 0x20, 0x3F, 0x20, 0x00, 0x00, 0x00},
    {0x08, 0xF8, 0x08, 0x00, 0x00, 0x08, 0xF8, 0x08,
     0x00, 0x1F, 0x20, 0x20, 0x20, 0x20, 0x1F, 0x00},
    {0x08, 0x78, 0x88, 0x00, 0x00, 0xC8, 0x38, 0x08,
     0x00, 0x00, 0x07, 0x38, 0x0E, 0x01, 0x00, 0x00},
    {0xF8, 0x08, 0x00, 0xF8, 0x00, 0x08, 0xF8, 0x00,
     0x03, 0x3C, 0x07, 0x00, 0x07, 0x3C, 0x03, 0x00},
    {0x08, 0x18, 0x68, 0x80, 0x80, 0x68, 0x18, 0x08,
     0x20, 0x30, 0x2C, 0x03, 0x03, 0x2C, 0x30, 0x20},
    {0x08, 0x38, 0xC8, 0x00, 0xC8, 0x38, 0x08, 0x00,
     0x00, 0x00, 0x20, 0x3F, 0x20, 0x00, 0x00, 0x00},
    {0x10, 0x08, 0x08, 0x08, 0xC8, 0x38, 0x08, 0x00,
     0x20, 0x38, 0x26, 0x21, 0x20, 0x20, 0x18, 0x00},
    {0x00, 0x00, 0x00, 0xFE, 0x02, 0x02, 0x02, 0x00,
     0x00, 0x00, 0x00, 0x7F, 0x40, 0x40, 0x40, 0x00},
    {0x00, 0x0C, 0x30, 0xC0, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x01, 0x06, 0x38, 0xC0, 0x00},
    {0x00, 0x02, 0x02, 0x02, 0xFE, 0x00, 0x00, 0x00,
     0x00, 0x40, 0x40, 0x40, 0x7F, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x04, 0x02, 0x02, 0x02, 0x04, 0x00,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
     0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80},
    {0x00, 0x02, 0x02, 0x04, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00,
     0x00, 0x19, 0x24, 0x22, 0x22, 0x22, 0x3F, 0x20},
    {0x08, 0xF8, 0x00, 0x80, 0x80, 0x00, 0x00, 0x00,
     0x00, 0x3F, 0x11, 0x20, 0x20, 0x11, 0x0E, 0x00},
    {0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00,
     0x00, 0x0E, 0x11, 0x20, 0x20, 0x20, 0x11, 0x00},
    {0x00, 0x00, 0x00, 0x80, 0x80, 0x88, 0xF8, 0x00,
     0x00, 0x0E, 0x11, 0x20, 0x20, 0x10, 0x3F, 0x20},
    {0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00,
     0x00, 0x1F, 0x22, 0x22, 0x22, 0x22, 0x13, 0x00},
    {0x00, 0x80, 0x80, 0xF0, 0x88, 0x88, 0x88, 0x18,
     0x00, 0x20, 0x20, 0x3F, 0x20, 0x20, 0x00, 0x00},
    {0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00,
     0x00, 0x6B, 0x94, 0x94, 0x94, 0x93, 0x60, 0x00},
    {0x08, 0xF8, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00,
     0x20, 0x3F, 0x21, 0x00, 0x00, 0x20, 0x3F, 0x20},
    {0x00, 0x80, 0x98, 0x98, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x20, 0x20, 0x3F, 0x20, 0x20, 0x00, 0x00},
    {0x00, 0x00, 0x00, 0x80, 0x98, 0x98, 0x00, 0x00,
     0x00, 0xC0, 0x80, 0x80, 0x80, 0x7F, 0x00, 0x00},
    {0x08, 0xF8, 0x00, 0x00, 0x80, 0x80, 0x80, 0x00,
     0x20, 0x3F, 0x24, 0x02, 0x2D, 0x30, 0x20, 0x00},
    {0x00, 0x08, 0x08, 0xF8, 0x00, 0x00, 0x00, 0x00,
     0x00, 0x20, 0x20, 0x3F, 0x20, 0x20, 0x00, 0x00},
    {0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00,
     0x20, 0x3F, 0x20, 0x00, 0x3F, 0x20, 0x00, 0x3F},
    {0x80, 0x80, 0x00, 0x80, 0x80, 0x80, 0x00, 0x00,
     0x20, 0x3F, 0x21, 0x00, 0x00, 0x20, 0x3F, 0x20},
    {0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00, 0x00,
     0x00, 0x1F, 0x20, 0x20, 0x20, 0x20, 0x1F, 0x00},
    {0x80, 0x80, 0x00, 0x80, 0x80, 0x00, 0x00, 0x00,
     0x80, 0xFF, 0xA1, 0x20, 0x20, 0x11, 0x0E, 0x00},
    {0x00, 0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x00,
     0x00, 0x0E, 0x11, 0x20, 0x20, 0xA0, 0xFF, 0x80},
    {0x80, 0x80, 0x80, 0x00, 0x80, 0x80, 0x80, 0x00,
     0x20, 0x20, 0x3F, 0x21, 0x20, 0x00, 0x01, 0x00},
    {0x00, 0x00, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00,
     0x00, 0x33, 0x24, 0x24, 0x24, 0x24, 0x19, 0x00},
    {0x00, 0x80, 0x80, 0xE0, 0x80, 0x80, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x1F, 0x20, 0x20, 0x00, 0x00},
    {0x80, 0x80, 0x00, 0x00, 0x00, 0x80, 0x80, 0x00,
     0x00, 0x1F, 0x20, 0x20, 0x20, 0x10, 0x3F, 0x20},
    {0x80, 0x80, 0x80, 0x00, 0x00, 0x80, 0x80, 0x80,
     0x00, 0x01, 0x0E, 0x30, 0x08, 0x06, 0x01, 0x00},
    {0x80, 0x80, 0x00, 0x80, 0x00, 0x80, 0x80, 0x80,
     0x0F, 0x30, 0x0C, 0x03, 0x0C, 0x30, 0x0F, 0x00},
    {0x00, 0x80, 0x80, 0x00, 0x80, 0x80, 0x80, 0x00,
     0x00, 0x20, 0x31, 0x2E, 0x0E, 0x31, 0x20, 0x00},
    {0x80, 0x80, 0x80, 0x00, 0x00, 0x80, 0x80, 0x80,
     0x80, 0x81, 0x8E, 0x70, 0x18, 0x06, 0x01, 0x00},
    {0x00, 0x80, 0x80, 0x80, 0x80, 0x80, 0x80, 0x00,
     0x00, 0x21, 0x30, 0x2C, 0x22, 0x21, 0x30, 0x00},
    {0x00, 0x00, 0x00, 0x00, 0x80, 0x7C, 0x02, 0x02,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x3F, 0x40, 0x40},
    {0x00, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00,
     0x00, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x00},
    {0x00, 0x02, 0x02, 0x7C, 0x80, 0x00, 0x00, 0x00,
     0x00, 0x40, 0x40, 0x3F, 0x00, 0x00, 0x00, 0x00},
    {0x00, 0x06, 0x01, 0x01, 0x02, 0x02, 0x04, 0x04,
     0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}
};



uint16_t scale[] = {196, 220, 247, 262, 294, 330, 349, 392, 440, 494, 523, 587, 659};


float transpose[] = {0.75, 0.79, 0.84, 0.89, 0.94, 1.0, 1.06, 1.12, 1.19, 1.26, 1.33, 1.41};


uint8_t voiceDuties[6] = {50, 40, 30, 20, 10, 25};


char recBeats[4] = {6, 8, 12, 16};



uint16_t major[] = {131, 165, 196, 262};
uint16_t minor[] = {131, 156, 196, 262};
uint16_t seventh[] = {131, 165, 196, 233};
uint16_t minorSev[] = {131, 156, 196, 233};
uint16_t majorSev[] = {131, 165, 196, 247};
uint16_t sevSusFour[] = {131, 175, 196, 233};
uint16_t minorSevFlatFiv[] = {131, 156, 185, 233};
uint16_t minorSix[] = {131, 156, 196, 220};
uint16_t aug[] = {131, 165, 208, 262};
uint16_t sevAug[] = {131, 165, 208, 233};
uint16_t dim[] = {131, 156, 185, 262};
uint16_t dimSev[] = {131, 156, 185, 220};
uint16_t susFour[] = {131, 175, 196, 262};
uint16_t susTwo[] = {131, 147, 196, 262};


uint16_t* chords[] =
{
    major, minor, seventh, minorSev, majorSev, sevSusFour, minorSevFlatFiv, minorSix, aug, sevAug, dim, dimSev, susFour, susTwo
};


uint8_t chordTypes1[8] = {0, 1, 1, 2, 0, 0, 2, 1};
uint8_t chordRoots1[8] = {5, 7, 9, 9, 10, 0, 0, 2};
uint8_t chordTypes2[8] = {4, 3, 3, 9, 4, 5, 2, 3};
uint8_t chordRoots2[8] = {5, 7, 9, 9, 10, 0, 0, 2};
uint8_t* chordTypeSets[] = {chordTypes1, chordTypes2};
uint8_t* chordRootSets[] = {chordRoots1, chordRoots2};


uint8_t mBassSet1[8] = {5, 7, 9, 1, 10, 4, 0, 2};
uint8_t mBassSet2[8] = {5, 7, 9, 8, 10, 11, 0, 2};
uint8_t mBassSet3[8] = {5, 7, 9, 1, 10, 3, 0, 2};
uint8_t* mBassSets[] = {mBassSet1, mBassSet2, mBassSet3};


char arpUser[32] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
char drumsUser[32] =
{
    3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0,
    3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0
};
char cymbalsUser[32] =
{
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
char fillDrumsUser[16] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0};
char fillCymbalsUser[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};


char arpBase[16] = {1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4, 1, 2, 3, 4};
char drumsBase[16] = {4, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0};


char chordLoop[32] =
{
    4, 4, 4, 4, 5, 5, 5, 5, 2, 2, 2, 2, 7, 7, 7, 7,
    1, 1, 1, 1, 5, 5, 5, 5, 0, 0, 0, 0, 0, 0, 0, 0
};


int8_t songMelody[] =
{
    36, 36, 0, 35, 35, 35, 0, 34, 34, 34, 0, 35, 35, 35, 35, 0,
    31, 0, 31, 0, 35, 0, 35, 0, 36, 0, 36, 0, 35, 35, 0, 0,
    34, 0, 34, 0, 33, 0, 33, 0, 32, 0, 32, 0, 31, 31, 0, 0,
    35, 0, 35, 0, 34, 0, 34, 0, 33, 0, 33, 0, 32, 32, 0, 0,
    35, 0, 35, 0, 34, 0, 34, 0, 33, 0, 33, 0, 32, 32, 0, 0,
    31, 0, 31, 0, 35, 0, 35, 0, 36, 0, 36, 0, 35, 35, 0, 0,
    34, 0, 34, 0, 33, 0, 33, 0, 32, 0, 32, 0, 31, 31, 0, 0,
    36, 36, 0, 35, 35, 35, 0, 34, 34, 34, 0, 35, 35, 35, 35, 0,
    31, 31, 0, 0, 0, 0, 0, 0
};

int8_t songAcmp[] =
{
    14, 14, 21, 13, 13, 13, 21, 12, 12, 12, 21, 14, 14, 15, 25, 15,
    11, 13, 15, 13, 17, 15, 13, 15, 14, 16, 21, 16, 13, 15, -21, 16,
    12, 14, -15, 21, 11, 15, 13, 15, 12, 14, 7, 12, 11, 15, 13, 15,
    11, 13, 15, 13, 14, 21, 16, 21, 11, 13, 15, 13, 15, 12, 7, 12,
    13, 15, 17, 15, 12, 16, 14, 16, 11, 13, -14, 16, 15, 12, 7, 12,
    11, 13, 15, 13, 17, 15, 13, 15, 14, 16, 21, 16, 13, 15, -21, 16,
    12, 14, -15, 21, 11, 15, 13, 15, 12, 14, 7, 12, 11, 15, 13, 15,
    14, 14, 21, 13, 13, 13, 21, 12, 12, 12, 21, 14, 14, 15, 25, 15,
    11, 0, 0, 0, 0, 0, 0, 0
};

char songDrums[] =
{
    1, 3, 3, 1, 3, 3, 2, 1, 3, 3, 3, 1, 3, 5, 2, 7,
    1, 3, 3, 1, 3, 3, 2, 3, 1, 3, 3, 1, 3, 3, 2, 3,
    1, 3, 3, 1, 3, 3, 2, 3, 1, 3, 3, 1, 3, 3, 2, 3,
    1, 3, 3, 1, 3, 3, 2, 3, 1, 3, 3, 1, 3, 3, 2, 3,
    1, 3, 3, 1, 3, 3, 2, 3, 1, 3, 3, 1, 3, 3, 2, 3,
    1, 3, 3, 1, 3, 3, 2, 3, 1, 3, 3, 1, 3, 3, 2, 3,
    1, 3, 3, 1, 3, 3, 2, 3, 1, 3, 3, 1, 3, 3, 2, 3,
    1, 3, 3, 1, 3, 3, 2, 1, 3, 3, 3, 1, 3, 5, 2, 7,
    1, 0, 0, 0, 0, 0, 0, 0
};

int8_t song2Melody[] =
{
    37, 41, 41, 0, 37, 41, 41, 0, 37, 41, 41, 0, 36, 35, 33, 32,
    35, 35, 0, 35, 36, 0, -36, 0, 37, 0, 0, 0, 0, 0, 31, 32,
    33, 0, 35, 0, 35, 35, 0, 36, 35, 0, 33, 0, 31, 31, 0, 32,
    33, 0, 33, 0, 32, 0, 31, 0, 32, 32, 32, 32, 0, 0, 31, 32,
    33, 0, 35, 0, 35, 35, 0, 36, 35, 0, 33, 0, 31, 31, 0, 32,
    33, 0, 33, 0, 32, 0, 32, 0, 31, 31, 31, 31, 0, 0, 0, 0,
    34, 34, 0, 0, 34, 34, 0, 35, 36, 0, 36, 36, 0, 0, 36, 0,
    35, 0, 35, 0, 33, 0, 31, 0, 32, 32, 32, 32, 0, 0, 31, 32,
    33, 0, 35, 0, 35, 35, 0, 36, 35, 0, 33, 0, 31, 31, 0, 32,
    33, 0, 33, 0, 32, 0, 32, 0, 31, 31, 31, 31, 0, 0, 0, 0,
    36, 0, 35, 36, 0, 35, -32, 33, 31, 31, 0, 0, 41, 0, 0, 0
};

int8_t song2Acmp[] =
{
    21, 0, 13, 15, 11, 21, 13, 15, 21, 0, 13, 15, 11, 21, 13, 15,
    12, 12, 0, 12, 13, 0, -14, 0, 15, 0, 0, 0, 5, -5, 6, 7,
    21, 0, 13, 15, 11, 21, 13, 15, 21, 0, 13, 15, 11, 21, 13, 15,
    21, 0, 13, 15, 11, 21, 13, 15, 15, 0, 7, 12, 5, 15, 7, 12,
    21, 0, 13, 15, 11, 21, 13, 15, 21, 0, 13, 15, 11, 21, 13, 15,
    21, 0, 13, 15, 5, 15, 7, 12, 11, 21, 13, 0, 14, 0, -14, 0,
    24, 0, 16, 21, 14, 24, 16, 21, 24, 0, 16, 21, 14, 24, 16, 21,
    21, 0, 13, 15, 11, 21, 13, 15, 15, 0, 7, 12, 5, 15, 7, 12,
    21, 0, 13, 15, 11, 21, 13, 15, 21, 0, 13, 15, 11, 21, 13, 15,
    21, 0, 13, 15, 5, 15, 7, 12, 21, 0, 13, 15, 11, 21, 13, 15,
    16, 0, 15, 16, 0, 15, -12, 13, 11, 0, 0, 0, 13, 0, 0, 0
};

char song2Drums[] =
{
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    2, 2, 0, 2, 2, 0, 2, 0, 2, 0, 0, 0, 4, 0, 0, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 2, 1, 0, 1, 0, 1, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0,
    2, 0, 2, 2, 0, 2, 2, 2, 2, 0, 0, 0, 1, 0, 0, 0
};


const char* voiceNames[VoiceMax] = {"Clarinet", "Pipe Organ", "Accordion", "Oboe", "Trumpet", "User", "Drums"};
const char* drumNames[10] =
{
    "             ", "Bass Drum    ", "Snare Drum   ", "Hi-Hat Closed", "Hi-Hat Open  ",
    "Tom High     ", "Tom Mid      ", "Tom Low      ", "Agogo High   ", "Agogo Low    "
};
const char* styleNames[StyleMax] =
{
    "8Beat", "16Beat 1", "16Beat 2", "Disco 1", "Disco 2", "Techno", "Slow Rock", "Rock & Roll",
    "Rock Shuffle", "Swing", "Bossanova", "Salsa", "Samba", "Rumba", "Tango", "Reggae 1", "Reggae 2",
    "Reggaeton", "March", "Waltz", "User"
};
const char* trackStatus[3] = {"Dr&Ap", "Drums", "Arpgo"};
const char* sectionStatus[4] = {"In&Ed", "Intro", "Endng", " OFF "};
const char* chordNames[8] = {"C ", "Dm", "Em", "E7", "F ", "G ", "G7", "Am"};
const char* sRecPartNames[3] = {"Drums", "Arpeggio", "Fill In"};
const char* beatNames[4] = {" 3/4", " 8Bt", " 6/8", "16Bt"};
const char* metronomeStatus[2] = {"MtrOFF", "MtrON "};
const char* chordTypeNames[] =
{
    "     ", "m    ", "7    ", "m7   ", "Maj7 ", "7sus4", "m7b5 ", "m6   ", "aug  ", "7aug ", "dim  ",
    "dim7 ", "sus4 ", "sus2 "
};
const char* chordRootNames[12] = {" G", "Ab", " A", "Bb", " B", " C", "C#", " D", "Eb", " E", " F", "F#"};
const char* songLoopStatus[2] = {"LpOFF", "LpON "};
const char* minusOneStatus[2] = {"AllPt", "MsOne"};
const char* songNames[SongMax] = {"Twinkle", "Oh, Susanna"};




void lampWrite(unsigned mask, int value)
{
    if (mask & LED1)
    {
        digitalWrite(lamps[0], value);
    }
    if (mask & LED2)
    {
        digitalWrite(lamps[1], value);
    }
    if (mask & LED3)
    {
        digitalWrite(lamps[2], value);
    }
}

void ledOn(unsigned mask)
{
    lampWrite(mask, HIGH);
}

void ledOff(unsigned mask)
{
    lampWrite(mask, LOW);
}



constexpr uint32_t audioRate = 48000;
constexpr size_t audioFrames = 48;
constexpr int pulseSwing = 9600;

struct PulseVoice
{
    uint32_t step;
    uint32_t threshold;
    int16_t high;
    int16_t low;

    void set(int hz, int duty)
    {
        if (hz <= 0 || hz >= int(audioRate / 2) || duty <= 0 || duty >= 100)
        {
            *this = {};
            return;
        }
        step = ((uint64_t(hz) << 32) + audioRate / 2) / audioRate;
        threshold = (uint64_t(duty) << 32) / 100;

        low = -(pulseSwing * duty / 100);
        high = low + pulseSwing;
    }

    int16_t sample(uint32_t &phase) const
    {
        if (!step)
        {
            phase = 0;
            return 0;
        }
        const int16_t result = phase < threshold ? high : low;
        phase += step;
        return result;
    }
};

static i2s_chan_handle_t audioTx = nullptr;
static portMUX_TYPE voiceLock = portMUX_INITIALIZER_UNLOCKED;
static PulseVoice voices[2] = {};

// Channel 1 is U1 / LS1 (left), 2 is U2 / LS2 (right), 0 selects both.
void startVoice(int hz, int percent, int channel)
{
    PulseVoice next = {};
    next.set(hz, percent);
    portENTER_CRITICAL(&voiceLock);
    if (channel == 0 || channel == 1) voices[0] = next;
    if (channel == 0 || channel == 2) voices[1] = next;
    portEXIT_CRITICAL(&voiceLock);
}

void stopVoice(int channel)
{
    startVoice(0, 0, channel);
}

void audioTask(void *)
{
    uint32_t phase[2] = {};
    int16_t pcm[2 * audioFrames];
    for (;;)
    {
        PulseVoice block[2];
        portENTER_CRITICAL(&voiceLock);
        block[0] = voices[0];
        block[1] = voices[1];
        portEXIT_CRITICAL(&voiceLock);
        for (size_t i = 0; i < audioFrames; ++i)
        {
            pcm[2 * i]     = block[0].sample(phase[0]);
            pcm[2 * i + 1] = block[1].sample(phase[1]);
        }
        size_t sent = 0;
        ESP_ERROR_CHECK(i2s_channel_write(audioTx, pcm, sizeof(pcm), &sent, portMAX_DELAY));
        ESP_ERROR_CHECK(sent == sizeof(pcm) ? ESP_OK : ESP_FAIL);
    }
}

void beginAudio()
{
    i2s_chan_config_t tx = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    tx.dma_desc_num = 3;
    tx.dma_frame_num = audioFrames;
    tx.auto_clear = true;
    ESP_ERROR_CHECK(i2s_new_channel(&tx, &audioTx, nullptr));
    i2s_std_config_t cfg = {};
    cfg.clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(audioRate);
    cfg.slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
    cfg.gpio_cfg.mclk = I2S_GPIO_UNUSED;
    cfg.gpio_cfg.bclk = bclkPin;
    cfg.gpio_cfg.ws = lrclkPin;
    cfg.gpio_cfg.dout = dataPin;
    cfg.gpio_cfg.din = I2S_GPIO_UNUSED;
    ESP_ERROR_CHECK(i2s_channel_init_std_mode(audioTx, &cfg));
    ESP_ERROR_CHECK(i2s_channel_enable(audioTx));
    ESP_ERROR_CHECK(xTaskCreate(audioTask, "audio", 4096, nullptr, 4, nullptr) == pdPASS
                    ? ESP_OK : ESP_ERR_NO_MEM);
}

void playTimedVoice(int hz, int ms, int percent, int channel)
{
    startVoice(hz, percent, channel);
    Delay_ms(ms);
    stopVoice(channel);
}


void liveMidi(int hz)
{
#if !ARDUINO_USB_MODE
    if (lastMidi >= 0)
    {
        midi.noteOff(lastMidi, 0, 1);
    }
    if (hz > 0)
    {
        lastMidi = (int)lround(69 + 12 * log2(hz / 440.0));
    }
    else
    {
        lastMidi = -1;
    }
    if (lastMidi >= 0)
    {
        midi.noteOn(lastMidi, 96, 1);
    }
#endif
}

void midiDrum(int drum, bool on)
{
#if !ARDUINO_USB_MODE
    const uint8_t gm[] = {0, 36, 38, 42, 46, 50, 47, 45, 67, 68};
    if (drum >= 1 && drum <= 9)
    {
        if (on)
        {
            midi.noteOn(gm[drum], 96, 10);
        }
        else
        {
            midi.noteOff(gm[drum], 0, 10);
        }
    }
#endif
}


void beginPanel()
{
    Serial0.begin(115200);


    for (int i = 0; i < 7; i++)
    {
        pinMode(keys[i], INPUT_PULLUP);
    }
    for (int i = 0; i < 5; i++)
    {
        pinMode(controls[i], INPUT_PULLUP);
    }
    for (int i = 0; i < 3; i++)
    {
        pinMode(lamps[i], OUTPUT);
        digitalWrite(lamps[i], LOW);
    }
    pinMode(encoderA, INPUT_PULLUP);
    pinMode(encoderB, INPUT_PULLUP);
    lastAB = digitalRead(encoderA) * 2 + digitalRead(encoderB);


    analogReadResolution(12);
    pinMode(xPin, INPUT);
    pinMode(yPin, INPUT);
    long sx = 0;
    long sy = 0;
    for (int i = 0; i < 32; i++)
    {
        sx = sx + analogRead(xPin);
        sy = sy + analogRead(yPin);
        delay(1);
    }
    centerX = constrain(sx / 32, 1300L, 2800L);
    centerY = constrain(sy / 32, 1300L, 2800L);

    beginAudio();

    // set up display (SDA = 8, SCL = 9, 400 kHz)
    Wire.begin(8, 9, 400000);
    Wire.beginTransmission(oled);
    hasOLED = (Wire.endTransmission() == 0);
    if (hasOLED)
    {
        const uint8_t initCommands[] = {0xae, 0xd5, 0x80, 0xa8, 0x3f, 0xd3, 0, 0x40, 0x8d, 0x14, 0x20, 0x02,
                                        0xa1, 0xc8, 0xda, 0x12, 0x81, 0x9f, 0xd9, 0xf1, 0xdb, 0x40, 0xa4, 0xa6, 0xaf};
        sendCommands(initCommands, sizeof(initCommands));
    }
    OLED_Clear();
    memset(shown, 0, sizeof(shown));

#if !ARDUINO_USB_MODE
    midi.begin();
    USB.begin();
#endif
}


void servicePanel()
{
    if (busy)
    {
        return;
    }
    busy = true;
    samplePanel();
    paint();
    busy = false;
}


void Delay_ms(int duration)
{
    servicePanel();
    uint32_t start = millis();
    while (duration > 0 && millis() - start < (uint32_t)duration)
    {
        delay(1);
        servicePanel();
    }
}




int chord(char number)
{
    uint16_t freq = 0;
    if (number == 0)
    {
        return 0;
    }
    number -= 1;
    double octaveFactor = pow(2, number / 4);
    if (mode != StyleRecFunc)
    {
        int chordType = chordTypeSets[chordSet - 1][curChord];
        int chordRoot = chordRootSets[chordSet - 1][curChord];
        double value = chords[chordType][number % 4] * octaveFactor;
        value = value * transpose[chordRoot];
        freq = value;
    }
    else
    {
        double value = majorSev[number % 4] * octaveFactor;
        freq = value;
    }
    return freq * transpose[tsp];
}


void showChord(char line, char num)
{
    if (isPlaying || (mode != ChordSetFunc && mAType == 1) || (mode == ChordSetFunc && knob == 1))
    {
        OLED_ShowString(line, num, chordRootNames[chordRootSets[chordSet - 1][curChord]]);
        OLED_ShowString(line, num + 2, chordTypeNames[chordTypeSets[chordSet - 1][curChord]]);
    }
    else if ((mode != ChordSetFunc && mAType == 2) || (mode == ChordSetFunc && knob == 2))
    {
        OLED_ShowString(line, num, chordRootNames[mBassSets[mBassSet - 1][curChord]]);
    }
}


void chordChange()
{
    vrX = JoyStick_GetX();
    vrY = JoyStick_GetY();
    if (vrX < 1324 && vrY < 1324)
    {
        curChord = 1;
    }
    else if (vrX > 2772 && vrY < 1324)
    {
        curChord = 3;
    }
    else if (vrX < 1324 && vrY > 2772)
    {
        curChord = 7;
    }
    else if (vrX > 2772 && vrY > 2772)
    {
        curChord = 5;
    }
    else if (vrX < 1024)
    {
        curChord = 0;
    }
    else if (vrX > 3072)
    {
        curChord = 4;
    }
    else if (vrY < 1024)
    {
        curChord = 2;
    }
    else if (vrY > 3072)
    {
        curChord = 6;
    }
}


void chordLooper(char i, char beat, char line, char num)
{
    if (beat == 6)
    {
        if (i % 2 == 0)
        {
            curChord = chordLoop[cLoopCur];
            cLoopCur += 1;
            if (i / 2 % 3 == 2)
            {
                cLoopCur += 1;
            }
            if (cLoopCur > cLoopBar * 4 - 1 && mode != ChordLoopFunc)
            {
                cLoopCur = 0;
            }
            if (line != 0 && num != 0)
            {
                showChord(line, num);
            }
        }
    }
    else
    {
        if (i % (beat / 4) == 0)
        {
            curChord = chordLoop[cLoopCur];
            cLoopCur += 1;
            if (cLoopCur > cLoopBar * 4 - 1 && mode != ChordLoopFunc)
            {
                cLoopCur = 0;
            }
            if (line != 0 && num != 0)
            {
                showChord(line, num);
            }
        }
    }
}


void beatLED(char i, char beat, char is2Bar)
{
    if (beat == 6)
    {
        switch (i / 2 % 3)
        {
            case 0:
                if (is2Bar == 0 || (i / 6) % 2 == 0)
                {
                    ledOn(LED1 | LED2 | LED3);
                }
                else
                {
                    ledOn(LED1);
                }
                break;
            case 1:
                ledOn(LED2);
                break;
            case 2:
                ledOn(LED3);
                break;
        }
    }
    else
    {
        switch (i / (beat / 4) % 4)
        {
            case 0:
                if (is2Bar == 0 || (i / beat) % 2 == 0)
                {
                    ledOn(LED1 | LED2 | LED3);
                }
                else
                {
                    ledOn(LED1 | LED2);
                }
                break;
            case 1:
                ledOn(LED1);
                break;
            case 2:
                ledOn(LED2);
                break;
            case 3:
                ledOn(LED3);
                break;
        }
    }
}


void introPlay(char introDrums[], char introCymbals[], char beat)
{
    isPlaying = 1;
    OLED_ShowString(2, 12, "     ");
    OLED_ShowString(4, 1, "OctDw OctUp Shrp");
    if (section == 0 || section == 1)
    {
        OLED_ShowString(3, 1, "Intro           ");
        for (int j = 0; j < beat; j++)
        {
            beatLED(j, beat, 1);
            if (track == 0 || track == 1)
            {
                playDrum(introDrums[j]);
                playDrum(introCymbals[j]);
            }
            else
            {
                Delay_ms(60);
            }
            switch (beat)
            {
                case 6:
                    Delay_ms(30000 / tempo - 60);
                    break;
                case 8:
                    Delay_ms(30000 / tempo - 60);
                    break;
                case 16:
                    Delay_ms(30000 / (tempo * 2) - 60);
                    break;
                case 12:
                    Delay_ms(20000 / tempo - 60);
                    break;
            }
            stopVoice(2);
            ledOff(LED1 | LED2 | LED3);
            if (Encoder_Get() != 0)
            {
                tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
                OLED_ShowNum(2, 8, tempo, 3);
            }
        }
    }
}


void endingPlay()
{
    if (section == 0 || section == 2)
    {
        if (track != 1)
        {
            OLED_ShowString(3, 1, "Ending   ");
            if (cLoopStatus == 0)
            {
                chordChange();
            }
            showChord(3, 10);
        }
        else
        {
            OLED_ShowString(3, 1, "Ending          ");
        }
        if (track != 2)
        {
            playDrum(1);
            playDrum(4);
        }
        if (track != 1)
        {
            playTimedVoice(chord(1), 60, voiceDuties[arpVoice - 1], 2);
            playTimedVoice(chord(2), 60, voiceDuties[arpVoice - 1], 2);
            playTimedVoice(chord(3), 60, voiceDuties[arpVoice - 1], 2);
            playTimedVoice(chord(4), 60, voiceDuties[arpVoice - 1], 2);
        }
        else
        {
            Delay_ms(240);
        }
        stopVoice(2);
    }
    Delay_ms(500);
    isPlaying = 0;
    OLED_ShowString(3, 1, "                ");
    OLED_ShowString(4, 1, "                ");
    Encoder_Clear();
}


void acmpPlay(char arp[], char drums[], char cymbals[], char fillDrums[], char fillCymbals[], int number, char beat)
{
    int n;
    introPlay(fillDrums, fillCymbals, beat);
    cLoopCur = 0;
    if (track != 1)
    {
        OLED_ShowString(3, 1, "Main     ");
        showChord(3, 10);
    }
    else
    {
        OLED_ShowString(3, 1, "Main            ");
    }
    while (1)
    {
        for (int i = 0; i < number; i++)
        {

            if (track != 1)
            {
                if (cLoopStatus == 0)
                {
                    chordChange();
                    if (vrX < 1324 || vrX > 2772 || vrY < 1324 || vrY > 2772)
                    {
                        showChord(3, 10);
                    }
                }
                else if (cLoopStatus == 1)
                {
                    chordLooper(i, beat, 3, 10);
                }
            }


            if (JoyStick_GetSW())
            {
                OLED_ShowString(3, 1, "Fill In         ");
                n = i % beat;
                for (int j = n; j < beat; j++)
                {
                    if (track != 1 && cLoopStatus == 1 && j != n)
                    {
                        chordLooper(j, beat, 0, 0);
                    }
                    beatLED(j, beat, 1);
                    if (track == 0 || track == 1)
                    {
                        playDrum(fillDrums[j]);
                        playDrum(fillCymbals[j]);
                    }
                    else
                    {
                        Delay_ms(60);
                    }
                    switch (beat)
                    {
                        case 6:
                            Delay_ms(30000 / tempo - 60);
                            break;
                        case 8:
                            Delay_ms(30000 / tempo - 60);
                            break;
                        case 16:
                            Delay_ms(30000 / (tempo * 2) - 60);
                            break;
                        case 12:
                            Delay_ms(20000 / tempo - 60);
                            break;
                    }
                    stopVoice(2);
                    ledOff(LED1 | LED2 | LED3);
                    if (Encoder_Get() != 0)
                    {
                        tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
                        OLED_ShowNum(2, 8, tempo, 3);
                    }
                    if (pressed(Key4))
                    {
                        if (track != 1 && cLoopStatus == 1)
                        {
                            chordLooper(j + 1, beat, 0, 0);
                        }
                        break;
                    }
                }
                if (track != 1)
                {
                    OLED_ShowString(3, 1, "Main     ");
                    showChord(3, 10);
                }
                else
                {
                    OLED_ShowString(3, 1, "Main            ");
                }
                break;
            }


            beatLED(i, beat, 1);


            if (track != 2)
            {
                playDrum(drums[i]);
            }
            else
            {
                Delay_ms(30);
            }
            if (track == 1)
            {
                playDrum(cymbals[i]);
                switch (beat)
                {
                    case 6:
                        Delay_ms(30000 / tempo - 60);
                        break;
                    case 8:
                        Delay_ms(30000 / tempo - 60);
                        break;
                    case 16:
                        Delay_ms(30000 / (tempo * 2) - 60);
                        break;
                    case 12:
                        Delay_ms(20000 / tempo - 60);
                        break;
                }
            }
            else
            {
                if (arp[i] != 0)
                {
                    switch (beat)
                    {
                        case 6:
                            playTimedVoice(chord(arp[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                        case 8:
                            playTimedVoice(chord(arp[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                        case 16:
                            playTimedVoice(chord(arp[i]), 30000 / (tempo * 2) - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                        case 12:
                            playTimedVoice(chord(arp[i]), 20000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                    }
                }
                else
                {
                    switch (beat)
                    {
                        case 6:
                            Delay_ms(30000 / tempo - 30);
                            break;
                        case 8:
                            Delay_ms(30000 / tempo - 30);
                            break;
                        case 16:
                            Delay_ms(30000 / (tempo * 2) - 30);
                            break;
                        case 12:
                            Delay_ms(20000 / tempo - 30);
                            break;
                    }
                }
            }
            stopVoice(2);
            ledOff(LED1 | LED2 | LED3);
            if (Encoder_Get() != 0)
            {
                tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
                OLED_ShowNum(2, 8, tempo, 3);
            }
            if (pressed(Key4))
            {
                if (track != 1 && cLoopStatus == 1)
                {
                    chordLooper(i + 1, beat, 0, 0);
                }
                break;
            }
        }
        if (pressed(Key4))
        {
            endingPlay();
            break;
        }
    }
}


void chordRec(char i, char beat)
{
    if (beat == 6)
    {
        if (i % 2 == 0)
        {
            chordLoop[cLoopCur] = curChord;
            cLoopCur += 1;
            if (i / 2 % 3 == 2)
            {
                cLoopCur += 1;
            }
        }
    }
    else
    {
        if (i % (beat / 4) == 0)
        {
            chordLoop[cLoopCur] = curChord;
            cLoopCur += 1;
        }
    }
}


void cLoopRec(char isRec)
{
    isPlaying = 1;
    char number = 16;
    char beat = 16;
    cLoopCur = 0;
    if (isRec == 1)
    {
        OLED_ShowString(1, 14, "Rec");
    }
    else if (isRec == 0)
    {
        OLED_ShowString(1, 14, "Ply");
    }
    OLED_ShowString(2, 6, ":");
    OLED_ShowString(3, 1, "          ");
    OLED_ShowString(4, 1, "            ");
    showChord(3, 1);
    while (cLoopCur <= cLoopBar * 4 - 1)
    {
        for (int i = 0; i < number; i++)
        {

            if (isRec == 1)
            {
                chordChange();
                chordRec(i, beat);
                if (vrX < 1324 || vrX > 2772 || vrY < 1324 || vrY > 2772)
                {
                    showChord(3, 1);
                }
            }
            else if (isRec == 0)
            {
                chordLooper(i, beat, 3, 1);
            }
            OLED_ShowNum(2, 8, (cLoopCur - 1) / 4 + 1, 1);


            beatLED(i, beat, 1);


            playDrum(drumsBase[i]);
            if (arpBase[i] != 0)
            {
                switch (beat)
                {
                    case 6:
                        playTimedVoice(chord(arpBase[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                        break;
                    case 8:
                        playTimedVoice(chord(arpBase[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                        break;
                    case 16:
                        playTimedVoice(chord(arpBase[i]), 30000 / (tempo * 2) - 30, voiceDuties[arpVoice - 1], 2);
                        break;
                    case 12:
                        playTimedVoice(chord(arpBase[i]), 20000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                        break;
                }
            }
            else
            {
                switch (beat)
                {
                    case 6:
                        Delay_ms(30000 / tempo - 30);
                        break;
                    case 8:
                        Delay_ms(30000 / tempo - 30);
                        break;
                    case 16:
                        Delay_ms(30000 / (tempo * 2) - 30);
                        break;
                    case 12:
                        Delay_ms(20000 / tempo - 30);
                        break;
                }
            }
            stopVoice(2);
            ledOff(LED1 | LED2 | LED3);
            if (pressed(Key4))
            {
                break;
            }
        }
        if (pressed(Key4))
        {
            Delay_ms(500);
            break;
        }
    }
    isPlaying = 0;
    OLED_ShowString(2, 6, "   ");
    OLED_ShowString(3, 1, "          ");
    Encoder_Clear();
}


void acmpClr()
{
    if (sRecPart == 3)
    {

        for (int i = 0; i < 16; i++)
        {
            fillDrumsUser[i] = 0;
            fillCymbalsUser[i] = 0;
        }
    }
    else
    {
        for (int i = 0; i < 32; i++)
        {
            if (sRecPart == 1)
            {

                drumsUser[i] = 0;
                cymbalsUser[i] = 0;
            }
            else if (sRecPart == 2)
            {

                arpUser[i] = 0;
            }
        }
    }
}


void acmpRec()
{
    recBuffer = 0;
    isPlaying = 1;
    OLED_ShowNum(2, 8, tempo, 3);
    OLED_ShowString(2, 13, "    ");
    OLED_ShowString(3, 1, "K: Tempo  ");
    if (sRecPart != 2)
    {
        OLED_ShowString(4, 1, "     Clear Agogo");
    }
    else
    {
        OLED_ShowString(4, 1, "     Clear      ");
    }
    char beat = recBeats[uSBeat];
    char number = beat * uSBar;
    while (1)
    {
        for (int i = 0; i < number; i++)
        {

            if (metronome == 1)
            {
                if (beat == 6)
                {
                    if ((i == 0 && sRecPart != 3) || (i / 2 % 3 == 0 && i % 2 == 0 && sRecPart == 3))
                    {
                        stopVoice(1);
                        startVoice(3000, 50, 1);
                    }
                    else if (i / 2 % 3 == 0 && i % 2 == 0)
                    {
                        stopVoice(1);
                        startVoice(2250, 50, 1);
                    }
                    else if (i / 2 % 3 != 0 && i % 2 == 0)
                    {
                        stopVoice(1);
                        startVoice(1500, 50, 1);
                    }
                }
                else
                {
                    if ((i == 0 && sRecPart != 3) || (i / (beat / 4) % 4 == 0 && i % (beat / 4) == 0 && sRecPart == 3))
                    {
                        stopVoice(1);
                        startVoice(3000, 50, 1);
                    }
                    else if (i / (beat / 4) % 4 == 0 && i % (beat / 4) == 0)
                    {
                        stopVoice(1);
                        startVoice(2250, 50, 1);
                    }
                    else if (i / (beat / 4) % 4 != 0 && i % (beat / 4) == 0)
                    {
                        stopVoice(1);
                        startVoice(1500, 50, 1);
                    }
                }
            }


            if (sRecPart == 1)
            {

                beatLED(i, beat, 1);
                if (drumsUser[i] == 0)
                {
                    drumsUser[i] = recBuffer;
                }
                else if (cymbalsUser[i] == 0)
                {
                    cymbalsUser[i] = recBuffer;
                }
                recBuffer = 0;
                playDrum(drumsUser[i]);
                playDrum(cymbalsUser[i]);
                switch (beat)
                {
                    case 6:
                        Delay_ms(30000 / tempo - 60);
                        break;
                    case 8:
                        Delay_ms(30000 / tempo - 60);
                        break;
                    case 16:
                        Delay_ms(30000 / (tempo * 2) - 60);
                        break;
                    case 12:
                        Delay_ms(20000 / tempo - 60);
                        break;
                }
            }
            else if (sRecPart == 2)
            {

                beatLED(i, beat, 1);
                if (arpUser[i] == 0)
                {
                    arpUser[i] = recBuffer;
                }
                recBuffer = 0;
                playDrum(drumsUser[i]);
                if (arpUser[i] != 0)
                {
                    switch (beat)
                    {
                        case 6:
                            playTimedVoice(chord(arpUser[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                        case 8:
                            playTimedVoice(chord(arpUser[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                        case 16:
                            playTimedVoice(chord(arpUser[i]), 30000 / (tempo * 2) - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                        case 12:
                            playTimedVoice(chord(arpUser[i]), 20000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                            break;
                    }
                }
                else
                {
                    switch (beat)
                    {
                        case 6:
                            Delay_ms(30000 / tempo - 30);
                            break;
                        case 8:
                            Delay_ms(30000 / tempo - 30);
                            break;
                        case 16:
                            Delay_ms(30000 / (tempo * 2) - 30);
                            break;
                        case 12:
                            Delay_ms(20000 / tempo - 30);
                            break;
                    }
                }
            }
            else if (sRecPart == 3)
            {

                beatLED(i, beat, 0);
                if (fillDrumsUser[i % beat] == 0)
                {
                    fillDrumsUser[i % beat] = recBuffer;
                }
                else if (fillCymbalsUser[i % beat] == 0)
                {
                    fillCymbalsUser[i % beat] = recBuffer;
                }
                recBuffer = 0;
                playDrum(fillDrumsUser[i % beat]);
                playDrum(fillCymbalsUser[i % beat]);
                switch (beat)
                {
                    case 6:
                        Delay_ms(30000 / tempo - 60);
                        break;
                    case 8:
                        Delay_ms(30000 / tempo - 60);
                        break;
                    case 16:
                        Delay_ms(30000 / (tempo * 2) - 60);
                        break;
                    case 12:
                        Delay_ms(20000 / tempo - 60);
                        break;
                }
            }
            stopVoice(1);
            stopVoice(2);
            ledOff(LED1 | LED2 | LED3);
            if (Encoder_Get() != 0)
            {
                tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
                OLED_ShowNum(2, 8, tempo, 3);
            }
            if (pressed(Key4))
            {
                break;
            }
            if (pressed(Key2))
            {
                acmpClr();
            }
        }
        if (pressed(Key4))
        {
            Delay_ms(500);
            isPlaying = 0;
            break;
        }
    }
}


void acmp(char style)
{
    if (style == 1)
    {

        char arp[16] = {1, 2, 3, 2, 4, 3, 2, 3, 1, 2, 3, 2, 4, 2, 3, 2};
        char drums[16] = {1, 3, 2, 1, 1, 3, 2, 3, 1, 3, 2, 1, 1, 3, 2, 1};
        char cymbals[16] = {3, 0, 3, 3, 3, 0, 3, 0, 3, 0, 3, 3, 3, 0, 3, 3};
        char fillDrums[8] = {1, 2, 2, 2, 2, 2, 2, 2};
        char fillCymbals[8] = {3, 3, 3, 4, 5, 5, 6, 7};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 16, 8);
    }
    else if (style == 2)
    {

        char arp[32] = {1, 2, 3, 4, 6, 4, 3, 2, 1, 2, 3, 4, 6, 4, 3, 2, 1, 2, 3, 4, 6, 4, 3, 2, 4, 3, 2, 1, 3, 2, 1, 2};
        char drums[32] = {1, 3, 3, 3, 2, 3, 3, 1, 1, 3, 3, 3, 2, 3, 3, 1, 1, 3, 3, 3, 2, 3, 3, 1, 1, 3, 1, 3, 2, 1, 3, 4};
        char cymbals[32] = {3, 0, 0, 0, 3, 0, 0, 3, 3, 0, 0, 0, 3, 0, 0, 3, 3, 0, 0, 0, 3, 0, 0, 3, 3, 0, 3, 0, 3, 3, 0, 0};
        char fillDrums[16] = {1, 0, 0, 0, 2, 0, 2, 2, 1, 2, 0, 2, 5, 5, 6, 7};
        char fillCymbals[16] = {3, 3, 3, 3, 3, 3, 3, 3, 4, 0, 0, 0, 0, 0, 0, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 32, 16);
    }
    else if (style == 4)
    {

        char arp[16] = {1, 0, 4, 5, 1, 4, 3, 5, 1, 3, 5, 0, 1, 3, 4, 5};
        char drums[16] = {1, 0, 3, 3, 2, 0, 3, 3, 1, 0, 3, 3, 2, 0, 3, 3};
        char cymbals[16] = {3, 0, 0, 0, 1, 0, 0, 0, 3, 0, 0, 0, 1, 0, 0, 0};
        char fillDrums[16] = {1, 2, 1, 0, 2, 0, 2, 2, 1, 1, 1, 1, 2, 0, 2, 1};
        char fillCymbals[16] = {4, 0, 3, 0, 1, 0, 4, 3, 6, 6, 7, 7, 1, 0, 4, 3};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 16, 16);
    }
    else if (style == 7)
    {

        char arp[24] = {1, 2, 3, 4, 3, 2, 1, 2, 3, 4, 3, 2, 1, 2, 3, 4, 3, 2, 4, 3, 2, 3, 2, 3};
        char drums[24] = {1, 3, 3, 2, 3, 1, 1, 3, 3, 2, 3, 3, 1, 3, 3, 2, 3, 1, 1, 3, 3, 2, 3, 1};
        char cymbals[24] = {3, 0, 0, 3, 0, 3, 3, 0, 0, 3, 0, 0, 3, 0, 0, 3, 0, 3, 3, 0, 0, 3, 0, 4};
        char fillDrums[12] = {1, 0, 0, 2, 0, 2, 1, 2, 2, 5, 6, 7};
        char fillCymbals[12] = {3, 3, 3, 3, 3, 3, 4, 0, 0, 0, 0, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 24, 12);
    }
    else if (style == 10)
    {

        char arp[12] = {5, 0, 0, 6, 0, 4, 3, 0, 0, 6, 0, 3};
        char drums[12] = {1, 0, 0, 2, 0, 0, 1, 0, 0, 2, 0, 0};
        char cymbals[12] = {4, 0, 0, 3, 0, 4, 4, 0, 0, 3, 0, 4};
        char fillDrums[12] = {1, 0, 0, 2, 0, 2, 1, 2, 2, 5, 6, 7};
        char fillCymbals[12] = {4, 0, 0, 3, 0, 4, 4, 0, 0, 0, 0, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 12, 12);
    }
    else if (style == 14)
    {

        char arp[32] = {1, 0, 6, 4, 3, 0, 2, 0, 1, 0, 1, 0, 2, 0, 3, 0, 1, 0, 6, 4, 3, 0, 2, 0, 1, 0, 1, 0, 2, 0, 3, 0};
        char drums[32] = {1, 0, 6, 6, 6, 0, 1, 0, 6, 0, 6, 0, 1, 0, 6, 0, 1, 0, 6, 6, 3, 0, 1, 0, 3, 0, 6, 0, 1, 0, 7, 0};
        char cymbals[32] = {3, 0, 0, 0, 0, 0, 3, 0, 1, 0, 0, 0, 3, 0, 0, 0, 6, 0, 0, 0, 0, 0, 6, 0, 1, 0, 0, 0, 7, 0, 0, 0};
        char fillDrums[16] = {1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0};
        char fillCymbals[16] = {6, 0, 0, 6, 3, 0, 6, 0, 6, 0, 0, 5, 5, 0, 7, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 32, 16);
    }
    else if (style == 15)
    {

        char arp[16] = {5, 0, 2, 0, 3, 0, 2, 3, 4, 5, 0, 2, 3, 0, 2, 3};
        char drums[16] = {2, 0, 2, 0, 2, 0, 2, 2, 2, 0, 2, 0, 2, 0, 2, 2};
        char cymbals[16] = {3, 0, 3, 0, 3, 0, 3, 4, 3, 0, 3, 0, 3, 0, 3, 4};
        char fillDrums[8] = {2, 2, 0, 2, 2, 0, 2, 2};
        char fillCymbals[8] = {3, 3, 0, 3, 3, 0, 4, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 16, 8);
    }
    else if (style == 19)
    {

        char arp[32] = {1, 0, 6, 0, 3, 0, 6, 0, 1, 0, 6, 0, 3, 0, 6, 0, 1, 0, 6, 0, 3, 0, 6, 0, 1, 0, 5, 4, 5, 0, 5, 0};
        char drums[32] = {1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 0, 1, 0, 2, 2, 2, 0, 2, 0};
        char cymbals[32] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 4, 0};
        char fillDrums[16] = {1, 0, 2, 2, 1, 0, 2, 2, 1, 2, 2, 2, 2, 0, 2, 2};
        char fillCymbals[16] = {4, 0, 3, 0, 4, 0, 3, 0, 4, 0, 3, 0, 3, 0, 4, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 32, 16);
    }
    else if (style == 20)
    {

        char arp[12] = {1, 2, 3, 2, 3, 2, 4, 2, 3, 2, 3, 2};
        char drums[12] = {1, 0, 2, 0, 2, 0, 1, 0, 2, 0, 2, 0};
        char cymbals[12] = {3, 3, 4, 3, 4, 3, 3, 3, 4, 3, 4, 3};
        char fillDrums[6] = {1, 2, 2, 0, 2, 2};
        char fillCymbals[6] = {3, 3, 3, 3, 4, 0};
        acmpPlay(arp, drums, cymbals, fillDrums, fillCymbals, 12, 6);
    }
    else if (style == 3)
    {

        char arp[] = {1, 0, 6, 4, 0, 3, 2, 0, 1, 0, 3, 2, 0, 4, 3, 2};
        char drums[] = {1, 0, 0, 3, 2, 0, 0, 3, 1, 0, 1, 3, 2, 0, 3, 0};
        char cymbals[] = {3, 0, 3, 0, 3, 0, 3, 4, 3, 0, 3, 0, 3, 0, 3, 4};
        char fill[] = {1, 2, 2, 2, 2, 2, 6, 7, 1, 2, 2, 2, 2, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 5)
    {

        char arp[] = {1, 0, 3, 2, 0, 4, 3, 0, 1, 0, 3, 6, 0, 4, 3, 2};
        char drums[] = {1, 0, 3, 0, 2, 3, 0, 3, 1, 0, 3, 0, 2, 3, 0, 3};
        char cymbals[] = {0, 0, 3, 3, 0, 0, 4, 3, 0, 0, 3, 3, 0, 0, 4, 3};
        char fill[] = {1, 0, 2, 0, 1, 2, 2, 7, 1, 0, 2, 0, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 6)
    {

        char arp[] = {1, 5, 0, 6, 1, 5, 3, 6, 1, 5, 0, 6, 1, 5, 3, 6};
        char drums[] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0};
        char cymbals[] = {0, 0, 3, 0, 2, 0, 4, 3, 0, 0, 3, 0, 2, 0, 4, 3};
        char fill[] = {1, 2, 0, 0, 1, 2, 6, 7, 1, 2, 0, 0, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 8)
    {

        char arp[] = {1, 2, 3, 2, 4, 3, 2, 3};
        char drums[] = {1, 3, 2, 3, 1, 3, 2, 1};
        char cymbals[] = {3, 0, 3, 0, 3, 0, 3, 4};
        char fill[] = {1, 2, 6, 5, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 8, 8);
    }
    else if (style == 9)
    {

        char arp[] = {1, 0, 3, 2, 0, 4, 1, 0, 3, 2, 0, 3};
        char drums[] = {1, 0, 3, 2, 0, 3, 1, 0, 3, 2, 0, 3};
        char cymbals[] = {3, 0, 4, 3, 0, 4, 3, 0, 4, 3, 0, 4};
        char fill[] = {1, 2, 2, 1, 2, 2, 6, 7, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 12, 12);
    }
    else if (style == 11)
    {

        char arp[] = {1, 0, 3, 0, 0, 2, 4, 0, 1, 0, 3, 0, 0, 2, 4, 3};
        char drums[] = {1, 0, 0, 3, 0, 1, 3, 0, 1, 0, 0, 3, 0, 1, 3, 0};
        char cymbals[] = {0, 0, 3, 0, 0, 3, 0, 0, 3, 0, 0, 3, 0, 0, 3, 0};
        char fill[] = {1, 0, 0, 2, 1, 2, 6, 7, 1, 0, 0, 2, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 12)
    {

        char arp[] = {1, 0, 0, 5, 0, 2, 3, 0, 1, 0, 3, 6, 0, 0, 2, 3};
        char drums[] = {1, 0, 0, 6, 0, 1, 2, 0, 0, 6, 1, 0, 0, 3, 1, 0};
        char cymbals[] = {3, 0, 0, 0, 3, 0, 0, 3, 3, 0, 0, 0, 3, 3, 0, 0};
        char fill[] = {1, 2, 2, 2, 1, 2, 6, 7, 1, 2, 2, 2, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 13)
    {

        char arp[] = {1, 0, 3, 2, 0, 4, 3, 2, 1, 0, 3, 2, 0, 5, 4, 2};
        char drums[] = {1, 0, 6, 0, 1, 0, 6, 3, 1, 0, 6, 0, 1, 0, 5, 3};
        char cymbals[] = {3, 0, 3, 4, 3, 0, 3, 4, 3, 0, 3, 4, 3, 0, 3, 4};
        char fill[] = {1, 0, 2, 0, 1, 0, 6, 7, 1, 0, 2, 0, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 16)
    {

        char arp[] = {0, 0, 1, 3, 0, 0, 2, 4, 0, 0, 1, 3, 0, 0, 4, 2};
        char drums[] = {1, 0, 0, 0, 2, 3, 0, 0, 1, 0, 0, 3, 2, 3, 0, 0};
        char cymbals[] = {0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0};
        char fill[] = {1, 2, 2, 1, 2, 2, 6, 7, 1, 2, 2, 1, 2, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 17)
    {

        char arp[] = {0, 0, 0, 5, 0, 0, 3, 4, 0, 0, 0, 5, 0, 0, 3, 2};
        char drums[] = {1, 0, 0, 3, 2, 0, 0, 3, 1, 0, 0, 3, 2, 3, 0, 3};
        char cymbals[] = {0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 4, 0};
        char fill[] = {1, 2, 2, 2, 1, 2, 6, 7, 1, 2, 2, 2, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == 18)
    {

        char arp[] = {1, 0, 0, 0, 3, 0, 2, 4, 1, 0, 0, 3, 0, 0, 4, 2};
        char drums[] = {1, 0, 0, 2, 0, 0, 1, 0, 2, 0, 1, 0, 0, 2, 0, 0};
        char cymbals[] = {3, 0, 3, 0, 3, 0, 3, 4, 3, 0, 3, 0, 3, 0, 3, 4};
        char fill[] = {1, 2, 2, 2, 6, 7, 1, 2, 2, 2, 6, 7, 1, 5, 6, 7};
        char accents[] = {3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 0, 3, 4};
        acmpPlay(arp, drums, cymbals, fill, accents, 16, 16);
    }
    else if (style == StyleMax)
    {

        acmpPlay(arpUser, drumsUser, cymbalsUser, fillDrumsUser, fillCymbalsUser, recBeats[uSBeat] * uSBar, recBeats[uSBeat]);
    }
}


int melodyFreq(int8_t note)
{
    uint16_t freq = 0;
    uint8_t isSharp = 0;
    if (note == 0)
    {
        return 0;
    }
    if (note < 0)
    {
        isSharp = 1;
        note = -note;
    }
    note += 2;
    double value = scale[note % 10] * pow(1.06, isSharp);
    value = value * pow(2, note / 10);
    value = value / 4;
    freq = value;
    return freq * transpose[tsp];
}


void songPlay(int8_t melody[], int8_t acmp[], char drums[], int number, char beat)
{
    isPlaying = 1;
    OLED_ShowString(2, 12, "     ");
    OLED_ShowString(3, 1, "K: Tempo  ");
    OLED_ShowString(4, 1, "OctDw OctUp Shrp");
    do
    {
        for (int i = 0; i < number; i++)
        {

            beatLED(i, beat, 0);


            playDrum(drums[i]);
            if (minusOne == 0 && noteStatus == 0)
            {
                startVoice(melodyFreq(melody[i]), voiceDuties[voice - 1], 1);
            }
            switch (beat)
            {
                case 6:
                    playTimedVoice(melodyFreq(acmp[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                    break;
                case 8:
                    playTimedVoice(melodyFreq(acmp[i]), 30000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                    break;
                case 16:
                    playTimedVoice(melodyFreq(acmp[i]), 30000 / (tempo * 2) - 30, voiceDuties[arpVoice - 1], 2);
                    break;
                case 12:
                    playTimedVoice(melodyFreq(acmp[i]), 20000 / tempo - 30, voiceDuties[arpVoice - 1], 2);
                    break;
            }
            stopVoice(2);
            ledOff(LED1 | LED2 | LED3);
            if (Encoder_Get() != 0)
            {
                tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
                OLED_ShowNum(2, 8, tempo, 3);
            }
            if (pressed(Key4))
            {
                break;
            }
        }
        if (pressed(Key4))
        {
            break;
        }
    } while (songLoop == 1);
    if (minusOne == 0 && noteStatus == 0)
    {
        stopVoice(1);
    }
    Delay_ms(500);
    isPlaying = 0;
    OLED_ShowString(4, 1, "                ");
}


void songStart(char song)
{
    if (song == 1)
    {
        songPlay(songMelody, songAcmp, songDrums, 136, 8);
    }
    else if (song == 2)
    {
        songPlay(song2Melody, song2Acmp, song2Drums, 176, 16);
    }
}


int mBass()
{
    uint16_t freq = 0;
    freq = (scale[3] / 2) * transpose[mBassSets[mBassSet - 1][curChord]];
    return freq * transpose[tsp];
}


void manualAcmp()
{
    chordChange();


    if ((mode != ChordSetFunc && mAType == 1) || (mode == ChordSetFunc && knob == 1))
    {
        if (mode == MAcmpFunc)
        {
            OLED_ShowString(1, 1, "1 Manual Chord");
            OLED_ShowString(4, 1, "Chord: ");
        }
        if (vrX < 1024 || vrX > 3072 || vrY < 1024 || vrY > 3072)
        {
            if (mode == MAcmpFunc)
            {
                showChord(4, 8);
            }
            startVoice(chord(mCNote), voiceDuties[arpVoice - 1], 2);
            mCNote++;
            if (mCNote > 4)
            {
                mCNote = 1;
            }
        }
    }


    else if ((mode != ChordSetFunc && mAType == 2) || (mode == ChordSetFunc && knob == 2))
    {
        if (mode == MAcmpFunc)
        {
            OLED_ShowString(1, 1, "2 Manual Bass ");
            OLED_ShowString(4, 1, "B.Note:");
        }
        if (vrX < 1024 || vrX > 3072 || vrY < 1024 || vrY > 3072)
        {
            if (mode == MAcmpFunc)
            {
                showChord(4, 9);
            }
            startVoice(mBass(), voiceDuties[arpVoice - 1], 2);
        }
    }

    if (vrX >= 1024 && vrX <= 3072 && vrY >= 1024 && vrY <= 3072)
    {
        stopVoice(2);
        mCNote = 1;
    }
}


void setChord()
{
    uint8_t rootSetConvert[7] = {5, 7, 9, 10, 0, 2, 4};
    if (knob == 1)
    {
        if (chordPart == 1)
        {
            chordRootSets[chordSet - 1][curChord] = (rootSetConvert[recBuffer - 1] + sharp) % 12;
        }
        else if (chordPart == 2)
        {
            chordTypeSets[chordSet - 1][curChord] = recBuffer - 1 + (7 * sharp);
        }
        playTimedVoice(chord(1), 60, voiceDuties[arpVoice - 1], 2);
        playTimedVoice(chord(2), 60, voiceDuties[arpVoice - 1], 2);
        playTimedVoice(chord(3), 60, voiceDuties[arpVoice - 1], 2);
        playTimedVoice(chord(4), 60, voiceDuties[arpVoice - 1], 2);
    }
    else if (knob == 2)
    {
        mBassSets[mBassSet - 1][curChord] = (rootSetConvert[recBuffer - 1] + sharp) % 12;
        playTimedVoice(mBass(), 240, voiceDuties[arpVoice - 1], 2);
    }
}


void playDrumOnChannel(uint16_t type, uint8_t channel)
{
    if (type != 0)
    {
        stopVoice(channel);
    }
    switch (type)
    {
        case 0:

            Delay_ms(30);
            break;
        case 1:

            playTimedVoice(80, 30, 50, channel);
            break;
        case 2:

            for (int i = 0; i < 15; i++)
            {
                startVoice(600, 50, channel);
                Delay_ms(1);
                startVoice(1200, 30, channel);
                Delay_ms(1);
            }
            stopVoice(channel);
            break;
        case 3:

            playTimedVoice(3000, 30, 10, channel);
            break;
        case 4:

            startVoice(3000, 10, channel);
            Delay_ms(30);
            break;
        case 5:

            for (int i = 500; i > 470; i--)
            {
                startVoice(i, 50, channel);
                Delay_ms(1);
            }
            stopVoice(channel);
            break;
        case 6:

            for (int i = 400; i > 370; i--)
            {
                startVoice(i, 50, channel);
                Delay_ms(1);
            }
            stopVoice(channel);
            break;
        case 7:

            for (int i = 300; i > 270; i--)
            {
                startVoice(i, 50, channel);
                Delay_ms(1);
            }
            stopVoice(channel);
            break;
        case 8:

            playTimedVoice(900, 30, 10, channel);
            break;
        case 9:

            playTimedVoice(600, 30, 10, channel);
            break;
    }
}

void playDrum(uint16_t type)
{
    playDrumOnChannel(type, 2);
}




void sendCommands(const uint8_t *bytes, size_t count)
{
    Wire.beginTransmission(oled);
    Wire.write(0);
    Wire.write(bytes, count);
    Wire.endTransmission();
}


void paint()
{
    if (!hasOLED || millis() - lastPaint < 12)
    {
        return;
    }
    lastPaint = millis();
    for (int r = 0; r < 4; r++)
    {
        int c = 0;
        while (c < 16)
        {
            if (screen[r][c] == shown[r][c])
            {
                c++;
                continue;
            }


            int start = c;
            while (c < 16 && c - start < 8 && screen[r][c] != shown[r][c])
            {
                c++;
            }


            for (int half = 0; half < 2; half++)
            {
                int x = start * 8;
                uint8_t cmd[3];
                cmd[0] = 0xb0 + r * 2 + half;
                cmd[1] = x % 16;
                cmd[2] = 0x10 + x / 16;
                sendCommands(cmd, 3);
                Wire.beginTransmission(oled);
                Wire.write(0x40);
                for (int i = start; i < c; i++)
                {
                    int letter = screen[r][i] - 32;
                    Wire.write(&OLED_F8x16[letter][8 * half], 8);
                }
                Wire.endTransmission();
            }
            for (int i = start; i < c; i++)
            {
                shown[r][i] = screen[r][i];
            }
        }
    }
}

void OLED_Clear()
{
    memset(screen, ' ', sizeof(screen));
}


void OLED_ShowString(int row, int col, const char* text)
{
    if (row < 1 || row > 4 || col < 1)
    {
        return;
    }
    int i = 0;
    while (text[i] != 0 && col <= 16)
    {
        unsigned char ch = text[i];
        if (ch >= 32 && ch <= 126)
        {
            screen[row - 1][col - 1] = ch;
        }
        else
        {
            screen[row - 1][col - 1] = ' ';
        }
        col++;
        i++;
    }
}

void OLED_ShowNum(int row, int col, int value, int width)
{
    char text[16];
    snprintf(text, sizeof(text), "%0*d", width, value);
    OLED_ShowString(row, col, text);
}

void OLED_ShowSignedNum(int row, int col, int value, int width)
{
    char text[16];
    snprintf(text, sizeof(text), "%+0*d", width + 1, value);
    OLED_ShowString(row, col, text);
}



// check a music key (4 ms debounce), returns true when it changed
bool checkKey(int i, uint32_t now)
{
    bool current = (digitalRead(keys[i]) == LOW);
    if (current != keyState[i].raw)
    {
        keyState[i].raw = current;
        keyState[i].changed = now;
    }
    if (keyState[i].down == keyState[i].raw || now - keyState[i].changed < 4)
    {
        return false;
    }
    keyState[i].down = keyState[i].raw;
    return true;
}


bool checkButton(int i, uint32_t now)
{
    bool current = (digitalRead(controls[i]) == LOW);
    if (current != buttonState[i].raw)
    {
        buttonState[i].raw = current;
        buttonState[i].changed = now;
    }
    if (buttonState[i].down == buttonState[i].raw || now - buttonState[i].changed < 4)
    {
        return false;
    }
    buttonState[i].down = buttonState[i].raw;
    return true;
}


void samplePanel()
{
    uint32_t now = millis();


    int ab = digitalRead(encoderA) * 2 + digitalRead(encoderB);
    quadrature = quadrature + transitions[lastAB * 4 + ab];
    lastAB = ab;
    if (abs(quadrature) >= 2)
    {
        if (quadrature > 0)
        {
            delta = constrain(delta + 1, -24, 24);
        }
        else
        {
            delta = constrain(delta - 1, -24, 24);
        }
        quadrature = 0;
    }


    for (int i = 0; i < 5; i++)
    {
        bool changed = checkButton(i, now);
        if (changed && i == 3 && buttonState[i].down && isPlaying)
        {
            stopLatched = true;
        }
    }
    if (!isPlaying)
    {
        stopLatched = false;
    }


    bool modifiers = false;
    if ((mode != StyleMode && mode != SongMode) || isPlaying)
    {
        modifiers = true;
    }
    if (modifiers)
    {
        if (buttonState[0].down)
        {
            oct = 0;
        }
        else if (buttonState[1].down)
        {
            oct = 2;
        }
        else
        {
            oct = 1;
        }
    }
    else
    {
        oct = 1;
    }
    if (modifiers && buttonState[2].down)
    {
        sharp = 1;
    }
    else
    {
        sharp = 0;
    }


    for (int i = 0; i < 7; i++)
    {
        if (checkKey(i, now))
        {
            if (keyState[i].down)
            {
                keyDown(i + 1);
            }
            else
            {
                keyUp(i + 1);
            }
        }
    }


    if (serialKey != 0 && now - serialKeyOn >= 160)
    {
        if (!keyState[serialKey - 1].down)
        {
            keyUp(serialKey);
        }
        serialKey = 0;
    }
    if (Serial0.available())
    {
        const int command = Serial0.read();
        if (command == 'T' && !isPlaying && !noteStatus && !drumStatus && mode == VoiceMode)
        {

            Serial0.println("LS1 left 440 Hz");
            playTimedVoice(440, 300, 50, 1);
            delay(150);
            Serial0.println("LS2 right 660 Hz");
            playTimedVoice(660, 300, 50, 2);
        }
        int key = command - '0';
        if (key >= 1 && key <= 7)
        {
            if (serialKey != 0 && !keyState[serialKey - 1].down)
            {
                keyUp(serialKey);
            }
            serialKey = key;
            serialKeyOn = now;
            keyDown(key);
        }
    }


    if (now - lastMirror >= 200 && memcmp(serialScreen, screen, sizeof(screen)) != 0)
    {
        lastMirror = now;
        memcpy(serialScreen, screen, sizeof(screen));
        Serial0.println();
        for (int row = 0; row < 4; row++)
        {
            Serial0.write((const uint8_t *)serialScreen[row], 16);
            Serial0.println();
        }
    }
}

bool pressed(int pin)
{
    for (int i = 0; i < 5; i++)
    {
        if (controls[i] == pin)
        {
            if (buttonState[i].down)
            {
                return true;
            }
            if (pin == Key4 && stopLatched)
            {
                return true;
            }
            return false;
        }
    }
    return false;
}


int axis(int pin, int middle, int sign)
{
    int v = analogRead(pin) - middle;
    int span;
    if (v >= 0)
    {
        span = 4095 - middle;
    }
    else
    {
        span = middle;
    }
    if (span < 1)
    {
        span = 1;
    }
    int result = 2048 + sign * v * 2047 / span;
    return constrain(result, 0, 4095);
}

int JoyStick_GetSW()
{
    return pressed(42);
}

int JoyStick_GetX()
{
    return axis(xPin, centerX, axisSignX);
}

int JoyStick_GetY()
{
    return axis(yPin, centerY, axisSignY);
}

int Encoder_Get()
{
    return delta;
}

void Encoder_Clear()
{
    delta = 0;
}


int Encoder_Var(int value, int step, int low, int high, int wrapLow, int wrapHigh)
{
    int d = delta;
    delta = 0;
    while (d != 0)
    {
        int n;
        if (d > 0)
        {
            n = 1;
        }
        else
        {
            n = -1;
        }
        value = value + n * step;
        d = d - n;
        if (value < low)
        {
            value = wrapLow;
        }
        else if (value > high)
        {
            value = wrapHigh;
        }
    }
    return value;
}


int Key_Var_Plus(int value, int step, int limit, int next)
{
    value = value + step;
    if (step > 0 && value > limit)
    {
        return next;
    }
    if (step < 0 && value < limit)
    {
        return next;
    }
    return value;
}


void keyDown(char keyNum)
{
    if (mode == StyleRecFunc || mode == ChordSetFunc)
    {

        recBuffer = keyNum;
        if (mode == ChordSetFunc)
        {
            setChord();
        }
        else if ((keyNum == 6 || keyNum == 7) && sharp == 1 && sRecPart != 2)
        {
            recBuffer = keyNum + 2;
        }
    }
    else
    {
        if (voice == DrumVoice)
        {

            if ((keyNum == 6 || keyNum == 7) && sharp == 1)
            {
                drumStatus = keyNum + 2;
            }
            else
            {
                drumStatus = keyNum;
            }
        }
        else
        {

            stopVoice(1);
            float base = scale[keyNum - 1 + sft] * transpose[tsp];
            double value = base * pow(2, oct) * pow(1.06, sharp);
            uint16_t freq = value;
            startVoice(freq, voiceDuties[voice - 1], 1);
            liveMidi(freq);
            noteStatus = keyNum;
        }
    }
}


void keyUp(char keyNum)
{
    if (noteStatus == keyNum)
    {
        liveMidi(0);
        stopVoice(1);
        noteStatus = 0;
    }
}




void instrumentTick()
{
    servicePanel();


    if (modeMenu == 1)
    {
        switch (mode)
        {
            case 1:
                OLED_ShowString(1, 7, "___");
                break;
            case 2:
                OLED_ShowString(3, 7, "___");
                break;
            case 3:
                OLED_ShowString(2, 2, "__");
                break;
            default:
                OLED_ShowString(2, 14, "__");
                break;
        }
        OLED_ShowString(2, 6, "Voice");
        OLED_ShowString(3, 1, "Song");
        OLED_ShowString(3, 13, "Func");
        OLED_ShowString(4, 6, "Style");
        vrX = JoyStick_GetX();
        vrY = JoyStick_GetY();
        if (vrX < 1024)
        {

            mode = StyleMode;
            modeMenu = 0;
            knob = 1;
            if (voice == DrumVoice)
            {
                voice = 1;
            }
            Delay_ms(200);
            OLED_Clear();
            Encoder_Clear();
        }
        else if (vrX > 3072)
        {

            mode = VoiceMode;
            modeMenu = 0;
            knob = 1;
            Delay_ms(200);
            OLED_Clear();
            Encoder_Clear();
        }
        else if (vrY < 1024)
        {

            mode = SongMode;
            modeMenu = 0;
            knob = 1;
            voice = 3;
            arpVoice = 1;
            tempo = 112;
            Delay_ms(200);
            OLED_Clear();
            Encoder_Clear();
        }
        else if (vrY > 3072)
        {

            mode = FuncMode;
            modeMenu = 0;
            knob = 1;
            if (voice == DrumVoice)
            {
                voice = 1;
            }
            Delay_ms(200);
            OLED_Clear();
            Encoder_Clear();
        }
        else if (JoyStick_GetSW())
        {

            modeMenu = 0;
            Delay_ms(200);
            OLED_Clear();
            Encoder_Clear();
        }
    }


    else if (mode == VoiceMode)
    {
        OLED_ShowNum(1, 1, voice, 1);
        OLED_ShowString(1, 3, voiceNames[voice - 1]);
        OLED_ShowString(3, 11, "M: Voc");
        if (voice != DrumVoice)
        {
            if (knob != 4)
            {
                OLED_ShowString(2, 1, "Tsp: ");
                OLED_ShowSignedNum(2, 6, tsp - 5, 1);
                OLED_ShowString(2, 8, "  Sft: ");
                OLED_ShowSignedNum(2, 15, sft - 3, 1);
            }
            OLED_ShowString(4, 1, "OctDw OctUp Shrp");
            manualAcmp();
        }
        else
        {
            OLED_ShowString(2, 1, "D:");
            if (drumStatus != 0)
            {
                OLED_ShowString(2, 4, drumNames[drumStatus]);
                midiDrum(drumStatus, true);
                playDrumOnChannel(drumStatus, 1);
                midiDrum(drumStatus, false);
                Delay_ms(70);
                stopVoice(1);
                drumStatus = 0;
            }
            OLED_ShowString(4, 1, "           Agogo");
        }
        if (pressed(Key4))
        {
            if (voice == UserVoice)
            {
                knob = Key_Var_Plus(knob, 1, 4, 1);
                Delay_ms(200);
            }
            else if (voice != DrumVoice)
            {
                knob = Key_Var_Plus(knob, 1, 3, 1);
                Delay_ms(200);
            }
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            stopVoice(2);
            mCNote = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (knob == 1)
        {
            OLED_ShowString(3, 1, "K: Voice  ");
            if (Encoder_Get() != 0)
            {
                voice = Encoder_Var(voice, 1, 1, VoiceMax, VoiceMax, 1);
                OLED_ShowString(1, 3, "              ");
                if (voice == DrumVoice)
                {
                    stopVoice(2);
                    mCNote = 1;
                    OLED_ShowString(2, 1, "D:              ");
                }
            }
        }
        else if (knob == 2)
        {
            OLED_ShowString(3, 1, "K: Transp ");
            tsp = Encoder_Var(tsp, 1, 0, 11, 0, 11);
        }
        else if (knob == 3)
        {
            OLED_ShowString(3, 1, "K: Shift  ");
            sft = Encoder_Var(sft, 1, 0, 6, 0, 6);
        }
        else if (knob == 4)
        {
            OLED_ShowString(2, 1, "Tone: ");
            OLED_ShowNum(2, 7, voiceDuties[5], 2);
            OLED_ShowString(2, 9, "        ");
            OLED_ShowString(3, 1, "K: Tone   ");
            voiceDuties[5] = Encoder_Var(voiceDuties[5], 1, 1, 50, 1, 50);
        }
    }


    else if (mode == StyleMode)
    {
        OLED_ShowNum(1, 1, style, 2);
        OLED_ShowString(1, 4, styleNames[style - 1]);
        OLED_ShowString(2, 1, "Tempo: ");
        OLED_ShowNum(2, 8, tempo, 3);
        if (knob != 4)
        {
            OLED_ShowString(2, 11, " ChrS");
            OLED_ShowNum(2, 16, chordSet, 1);
        }
        OLED_ShowString(3, 11, "M: Sty");
        OLED_ShowString(4, 1, "Play ");
        OLED_ShowString(4, 6, trackStatus[track]);
        OLED_ShowString(4, 12, sectionStatus[section]);
        manualAcmp();
        if (pressed(Key1))
        {
            acmp(style);
        }
        if (pressed(Key2))
        {
            track = Key_Var_Plus(track, 1, 2, 0);
            Delay_ms(200);
        }
        if (pressed(Key3))
        {
            section = Key_Var_Plus(section, 1, 3, 0);
            Delay_ms(200);
        }
        if (pressed(Key4))
        {
            knob = Key_Var_Plus(knob, 1, 4, 1);
            Delay_ms(200);
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            stopVoice(2);
            mCNote = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (knob == 1)
        {
            OLED_ShowString(3, 1, "K: Style  ");
            if (Encoder_Get() != 0)
            {
                style = Encoder_Var(style, 1, 1, StyleMax, StyleMax, 1);
                OLED_ShowString(1, 3, "              ");
            }
        }
        else if (knob == 2)
        {
            OLED_ShowString(3, 1, "K: Tempo  ");
            tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
        }
        else if (knob == 3)
        {
            OLED_ShowString(3, 1, "K: ChrSet ");
            chordSet = Encoder_Var(chordSet, 1, 1, ChordSetMax, ChordSetMax, 1);
        }
        else if (knob == 4)
        {
            OLED_ShowString(2, 11, " ArpV");
            OLED_ShowNum(2, 16, arpVoice, 1);
            OLED_ShowString(3, 1, "K: ArpVoc ");
            arpVoice = Encoder_Var(arpVoice, 1, 1, VoiceMax - 1, VoiceMax - 1, 1);
        }
    }


    else if (mode == SongMode)
    {
        OLED_ShowNum(1, 1, song, 1);
        OLED_ShowString(1, 3, songNames[song - 1]);
        OLED_ShowString(2, 1, "Tempo: ");
        OLED_ShowNum(2, 8, tempo, 3);
        if (knob != 4)
        {
            OLED_ShowString(2, 11, " MldV");
            OLED_ShowNum(2, 16, voice, 1);
        }
        OLED_ShowString(3, 11, "M: Sng");
        OLED_ShowString(4, 1, "Play");
        OLED_ShowString(4, 6, songLoopStatus[songLoop]);
        OLED_ShowString(4, 12, minusOneStatus[minusOne]);
        if (pressed(Key1))
        {
            songStart(song);
        }
        if (pressed(Key2))
        {
            songLoop = Key_Var_Plus(songLoop, 1, 1, 0);
            Delay_ms(200);
        }
        if (pressed(Key3))
        {
            minusOne = Key_Var_Plus(minusOne, 1, 1, 0);
            Delay_ms(200);
        }
        if (pressed(Key4))
        {
            knob = Key_Var_Plus(knob, 1, 4, 1);
            Delay_ms(200);
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (knob == 1)
        {
            OLED_ShowString(3, 1, "K: Song   ");
            if (Encoder_Get() != 0)
            {
                song = Encoder_Var(song, 1, 1, SongMax, SongMax, 1);
                OLED_ShowString(1, 3, "              ");
            }
        }
        else if (knob == 2)
        {
            OLED_ShowString(3, 1, "K: Tempo  ");
            tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
        }
        else if (knob == 3)
        {
            OLED_ShowString(3, 1, "K: MldyVc ");
            voice = Encoder_Var(voice, 1, 1, VoiceMax - 1, VoiceMax - 1, 1);
        }
        else if (knob == 4)
        {
            OLED_ShowString(2, 11, " AcmV");
            OLED_ShowNum(2, 16, arpVoice, 1);
            OLED_ShowString(3, 1, "K: AcmpVc ");
            arpVoice = Encoder_Var(arpVoice, 1, 1, VoiceMax - 1, VoiceMax - 1, 1);
        }
    }


    else if (mode == FuncMode)
    {
        OLED_ShowString(1, 1, "Manual Acmp");
        OLED_ShowString(2, 1, "Chord/M.B.Set");
        OLED_ShowString(3, 1, "Style Creator");
        OLED_ShowString(4, 1, "Chord Looper");
        OLED_ShowString(func, 15, "<-");
        if (Encoder_Get() != 0)
        {
            func = Encoder_Var(func, 1, 1, FuncMax, FuncMax, 1);
            OLED_ShowString(1, 15, "  ");
            OLED_ShowString(2, 15, "  ");
            OLED_ShowString(3, 15, "  ");
            OLED_ShowString(4, 15, "  ");
        }
        if (pressed(Key4))
        {
            mode = func + 4;
            knob = 1;
            Delay_ms(200);
            OLED_Clear();
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
    }


    else if (mode == MAcmpFunc)
    {
        if (mAType == 1)
        {
            OLED_ShowString(2, 1, "ChrdSet");
            OLED_ShowNum(2, 8, chordSet, 1);
        }
        else if (mAType == 2)
        {
            OLED_ShowString(2, 1, "M.B.Set");
            OLED_ShowNum(2, 8, mBassSet, 1);
        }
        OLED_ShowString(2, 9, " AcmpVc");
        OLED_ShowNum(2, 16, arpVoice, 1);
        OLED_ShowString(3, 11, "F: MAc");
        manualAcmp();
        if (pressed(Key4))
        {
            knob = Key_Var_Plus(knob, 1, 3, 1);
            Delay_ms(200);
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            stopVoice(2);
            mCNote = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (knob == 1)
        {
            OLED_ShowString(3, 1, "K: Type   ");
            if (Encoder_Get() != 0)
            {
                mAType = Encoder_Var(mAType, 1, 1, 2, 2, 1);
                OLED_ShowString(4, 8, "         ");
            }
        }
        else if (knob == 2)
        {
            if (mAType == 1)
            {
                OLED_ShowString(3, 1, "K: ChrSet ");
                chordSet = Encoder_Var(chordSet, 1, 1, ChordSetMax, ChordSetMax, 1);
            }
            else if (mAType == 2)
            {
                OLED_ShowString(3, 1, "K: MB.Set ");
                mBassSet = Encoder_Var(mBassSet, 1, 1, MBassSetMax, MBassSetMax, 1);
            }
        }
        else if (knob == 3)
        {
            OLED_ShowString(3, 1, "K: AcmpVc ");
            arpVoice = Encoder_Var(arpVoice, 1, 1, VoiceMax - 1, VoiceMax - 1, 1);
        }
    }


    else if (mode == ChordSetFunc)
    {
        if (knob == 1)
        {
            OLED_ShowString(1, 1, "Chord Set ");
            OLED_ShowNum(1, 11, chordSet, 1);
            OLED_ShowString(2, 1, "Chord ");
            OLED_ShowNum(2, 7, curChord + 1, 1);
            OLED_ShowString(2, 8, ": ");
            OLED_ShowString(3, 11, "F: ChS");
            OLED_ShowString(4, 1, "Root  Type ");
            if (chordPart == 1)
            {
                OLED_ShowString(3, 1, " __       ");
                OLED_ShowString(4, 12, "Sharp");
            }
            else if (chordPart == 2)
            {
                OLED_ShowString(3, 1, "       __ ");
                OLED_ShowString(4, 12, "Shift");
            }
            showChord(2, 10);
            if (pressed(Key1))
            {
                chordPart = 1;
            }
            if (pressed(Key2))
            {
                chordPart = 2;
            }
            chordSet = Encoder_Var(chordSet, 1, 1, ChordSetMax, ChordSetMax, 1);
        }
        else if (knob == 2)
        {
            OLED_ShowString(1, 1, "M.Bass Set ");
            OLED_ShowNum(1, 12, mBassSet, 1);
            OLED_ShowString(2, 1, "B.Note ");
            OLED_ShowNum(2, 8, curChord + 1, 1);
            OLED_ShowString(2, 9, ": ");
            OLED_ShowString(3, 11, "F: MBS");
            OLED_ShowString(4, 12, "Sharp");
            showChord(2, 11);
            mBassSet = Encoder_Var(mBassSet, 1, 1, MBassSetMax, MBassSetMax, 1);
        }
        manualAcmp();
        if (pressed(Key4))
        {
            knob = Key_Var_Plus(knob, 1, 2, 1);
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            stopVoice(2);
            mCNote = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
    }


    else if (mode == StyleRecFunc)
    {
        OLED_ShowString(1, 1, "Part: ");
        OLED_ShowString(1, 7, sRecPartNames[sRecPart - 1]);
        OLED_ShowString(2, 1, "Tempo: ");
        OLED_ShowNum(2, 8, tempo, 3);
        if (knob != 4)
        {
            OLED_ShowString(2, 13, beatNames[uSBeat]);
        }
        OLED_ShowString(3, 11, "F: StC");
        OLED_ShowString(4, 1, "Rec Clear ");
        OLED_ShowString(4, 11, metronomeStatus[metronome]);
        if (pressed(Key1))
        {
            acmpRec();
        }
        if (pressed(Key2))
        {
            acmpClr();
            Delay_ms(200);
        }
        if (pressed(Key3))
        {
            metronome = Key_Var_Plus(metronome, 1, 1, 0);
            Delay_ms(200);
        }
        if (pressed(Key4))
        {
            knob = Key_Var_Plus(knob, 1, 4, 1);
            Delay_ms(200);
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (knob == 1)
        {
            OLED_ShowString(3, 1, "K: RecPt  ");
            if (Encoder_Get() != 0)
            {
                sRecPart = Encoder_Var(sRecPart, 1, 1, 3, 3, 1);
                OLED_ShowString(1, 7, "          ");
            }
        }
        else if (knob == 2)
        {
            OLED_ShowString(3, 1, "K: Tempo  ");
            tempo = Encoder_Var(tempo, TempoStep, 40, 240, 40, 240);
        }
        else if (knob == 3)
        {
            OLED_ShowString(3, 1, "K: Beat   ");
            uSBeat = Encoder_Var(uSBeat, 1, 0, 3, 3, 0);
        }
        else if (knob == 4)
        {
            OLED_ShowNum(2, 13, uSBar, 1);
            OLED_ShowString(2, 14, "Bar");
            OLED_ShowString(3, 1, "K: Bar    ");
            uSBar = Encoder_Var(uSBar, 1, 1, 2, 1, 2);
        }
    }


    else if (mode == ChordLoopFunc)
    {
        OLED_ShowString(1, 1, "Chord Looper");
        if (cLoopStatus == 0)
        {
            OLED_ShowString(1, 14, "OFF");
        }
        else if (cLoopStatus == 1)
        {
            OLED_ShowString(1, 14, "ON ");
        }
        OLED_ShowNum(2, 1, cLoopBar, 1);
        OLED_ShowString(2, 2, "-Bar");
        OLED_ShowString(3, 11, "F: CLp");
        OLED_ShowString(4, 1, "Rec Playback    ");
        if (pressed(Key1))
        {
            tempo = 120;
            cLoopRec(1);
        }
        if (pressed(Key2))
        {
            tempo = 120;
            cLoopRec(0);
        }
        if (pressed(Key4))
        {
            knob = Key_Var_Plus(knob, 1, 2, 1);
            Delay_ms(200);
        }
        if (JoyStick_GetSW())
        {
            modeMenu = 1;
            Delay_ms(200);
            OLED_Clear();
            return;
        }
        if (knob == 1)
        {
            OLED_ShowString(3, 1, "K: Enable ");
            cLoopStatus = Encoder_Var(cLoopStatus, 1, 0, 1, 0, 1);
        }
        else if (knob == 2)
        {
            OLED_ShowString(3, 1, "K: Bar    ");
            cLoopBar = Encoder_Var(cLoopBar, 4, 4, 8, 4, 8);
        }
    }
}


void setup()
{
    beginPanel();
}


void loop()
{
    instrumentTick();
    Delay_ms(4);
}
