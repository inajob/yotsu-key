#include "ch32fun.h"
#include "core.h"

// Pins (silkscreen): keys 0(PA1) 1(PA2) 10(PD0) 5(PC3), OLED SDA 3(PC1) SCL 4(PC2),
// OLED power 12(PD2) via 2SA1015 (Low=ON), buzzer 15(PD5)
static const int key_pins[4] = {PA1, PA2, PD0, PC3};

static void i2c_delay(void){ __asm volatile("nop;nop;nop;nop"); }
static void sda(int v){ if(v) GPIOC->BSHR = 1<<1; else GPIOC->BCR = 1<<1; }
static void scl(int v){ if(v) GPIOC->BSHR = 1<<2; else GPIOC->BCR = 1<<2; }
static void i2c_start(void){ sda(1); scl(1); i2c_delay(); sda(0); i2c_delay(); scl(0); }
static void i2c_stop(void){ sda(0); scl(1); i2c_delay(); sda(1); i2c_delay(); }
static void i2c_byte(unsigned char b){
  for(int i=0;i<8;i++){ sda((b>>7)&1); b<<=1; i2c_delay(); scl(1); i2c_delay(); scl(0); }
  sda(1); i2c_delay(); scl(1); i2c_delay(); scl(0); // ACK clock
}
static void oled_cmd(unsigned char c){ i2c_start(); i2c_byte(0x78); i2c_byte(0x00); i2c_byte(c); i2c_stop(); }
static void oled_init(void){
  static const unsigned char init[] = {
    0xAE,0xD5,0x80,0xA8,0x1F,0xD3,0x00,0x40,0x8D,0x14,0x20,0x00,
    0xA1,0xC8,0xDA,0x02,0x81,0x8F,0xD9,0xF1,0xDB,0x40,0xA4,0xA6,0xAF};
  for(unsigned i=0;i<sizeof(init);i++) oled_cmd(init[i]);
}
static void oled_flush(void){
  oled_cmd(0x21); oled_cmd(0); oled_cmd(127);
  oled_cmd(0x22); oled_cmd(0); oled_cmd(3);
  i2c_start(); i2c_byte(0x78); i2c_byte(0x40);
  unsigned char *fb = fb_ptr();
  for(int i=0;i<512;i++) i2c_byte(fb[i]);
  i2c_stop();
}

static void tone(int freq, int ms){
  int half = 500000 / freq;
  int cycles = (freq * ms) / 1000;
  for(int i=0;i<cycles;i++){
    funDigitalWrite(PD5, FUN_HIGH); Delay_Us(half);
    funDigitalWrite(PD5, FUN_LOW);  Delay_Us(half);
  }
}
static const short scale[11] = {262,294,330,392,440,523,587,659,784,880,1047};
static const short jingles[6][8] = {
  {523,659,784,1047,1319,0,0,0},
  {784,659,784,1047,784,1319,0,0},
  {262,392,523,659,784,1047,0,0},
  {1047,784,880,1047,1319,1568,0,0},
  {523,523,659,784,659,1047,1319,0},
  {659,784,988,784,1047,1319,1568,2093}};
static void play_press(int k, unsigned int total, int combo){
  static const int base[4] = {0,2,4,5};
  int idx = base[k] + (combo-1 > 6 ? 6 : combo-1);
  if(idx > 10) idx = 10;
  tone(scale[idx], 70);
  if(total % 25 == 0){
    const short *j = jingles[(total/25 - 1) % 6];
    for(int i=0;i<8 && j[i];i++) tone(j[i], 110);
  } else if(total % 10 == 0){
    tone(784, 90); tone(1047, 120);
  }
}

int main(void){
  SystemInit();
  // UIAPduino seamless switch: reset button toggles write-wait / run mode
  if (FLASH->STATR & (1<<14)) NVIC_SystemReset();
  FLASH->KEYR = FLASH_KEY1;
  FLASH->KEYR = FLASH_KEY2;
  FLASH->BOOT_MODEKEYR = FLASH_KEY1;
  FLASH->BOOT_MODEKEYR = FLASH_KEY2;
  FLASH->STATR |= (1<<14);
  FLASH->CTLR = CR_LOCK_Set;
  funGpioInitAll();
  funPinMode(PD4, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
  for(int i=0;i<4;i++) funPinMode(key_pins[i], GPIO_CNF_IN_PUPD);
  for(int i=0;i<4;i++) funDigitalWrite(key_pins[i], FUN_HIGH); // pull-up
  funPinMode(PC1, GPIO_Speed_10MHz | GPIO_CNF_OUT_OD);
  funPinMode(PC2, GPIO_Speed_10MHz | GPIO_CNF_OUT_OD);
  funPinMode(PD2, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
  funPinMode(PD5, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
  funDigitalWrite(PD2, FUN_LOW); // OLED power ON via 2SA1015
  Delay_Ms(50);
  oled_init();

  int prev[4] = {1,1,1,1};
  int combo = 0, idle = 0;
  while(1){
    for(int k=0;k<4;k++){
      int v = funDigitalRead(key_pins[k]);
      if(prev[k] && !v){
        press(k);
        combo = (idle < 14) ? combo + 1 : 1;
        idle = 0;
        unsigned int total = get_count(0)+get_count(1)+get_count(2)+get_count(3);
        play_press(k, total, combo);
      }
      prev[k] = v;
    }
    step();
    oled_flush();
    idle++;
    Delay_Ms(16);
  }
}
