#include "ch32fun.h"
#include "core.h"

// Pins (silkscreen): keys 0(PA1) 1(PA2) 10(PD0) 5(PC3), OLED SDA 3(PC1) SCL 4(PC2),
// OLED power 12(PD2) via 2SA1015 (Low=ON), buzzer 15(PD5)
static const int key_pins[4] = {PA1, PA2, PD0, PC3};

// Hardware I2C1: PC1=SDA, PC2=SCL, 1MHz bus
static void i2c_init(void){
  RCC->APB1PCENR |= RCC_I2C1EN;
  RCC->APB2PCENR |= RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO;
  GPIOC->CFGLR &= ~(0xf<<(4*1));
  GPIOC->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_OD_AF)<<(4*1);
  GPIOC->CFGLR &= ~(0xf<<(4*2));
  GPIOC->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_OD_AF)<<(4*2);
  RCC->APB1PRSTR |= RCC_I2C1EN;
  RCC->APB1PRSTR &= ~RCC_I2C1EN;
  I2C1->CTLR2 = (I2C1->CTLR2 & ~I2C_CTLR2_FREQ) | (12 & I2C_CTLR2_FREQ);
  I2C1->CKCFGR = I2C_CKCFGR_FS | I2C_CKCFGR_DUTY | 2;
  I2C1->CTLR1 |= I2C_CTLR1_PE | I2C_CTLR1_ACK;
}
static int i2c_wait(unsigned int mask){
  for(int t=0;t<100000;t++){
    unsigned int st = I2C1->STAR1 | (I2C1->STAR2<<16);
    if((st & mask) == mask) return 1;
  }
  return 0;
}
static void i2c_send(unsigned char ctrl, const unsigned char *data, int n){
  for(int t=0;t<100000 && (I2C1->STAR2 & I2C_STAR2_BUSY);t++);
  I2C1->CTLR1 |= I2C_CTLR1_START;
  if(!i2c_wait(0x00030001)) return;
  I2C1->DATAR = 0x78;
  if(!i2c_wait(0x00070082)) return;
  I2C1->DATAR = ctrl;
  for(int i=0;i<n;i++){
    for(int t=0;t<100000 && !(I2C1->STAR1 & I2C_STAR1_TXE);t++);
    I2C1->DATAR = data[i];
  }
  if(!i2c_wait(0x00070084)) return;
  I2C1->CTLR1 |= I2C_CTLR1_STOP;
}
static void oled_cmd(unsigned char c){ i2c_send(0x00, &c, 1); }
static void oled_init(void){
  static const unsigned char init[] = {
    0xAE,0xD5,0x80,0xA8,0x1F,0xD3,0x00,0x40,0x8D,0x14,0x20,0x00,
    0xA1,0xC8,0xDA,0x02,0x81,0x8F,0xD9,0xF1,0xDB,0x40,0xA4,0xA6,0xAF};
  for(unsigned i=0;i<sizeof(init);i++) oled_cmd(init[i]);
}
static void oled_flush(void){
  oled_cmd(0x21); oled_cmd(0); oled_cmd(127);
  oled_cmd(0x22); oled_cmd(0); oled_cmd(3);
  i2c_send(0x40, fb_ptr(), 512);
}

static int oled_on = 1;
static void oled_power_off(void){
  oled_cmd(0xAE);
  funDigitalWrite(PD2, FUN_HIGH);      // 2SA1015 OFF
  I2C1->CTLR1 &= ~I2C_CTLR1_PE;
  GPIOC->CFGLR &= ~(0xf<<(4*1)); GPIOC->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP)<<(4*1);
  GPIOC->CFGLR &= ~(0xf<<(4*2)); GPIOC->CFGLR |= (GPIO_Speed_10MHz | GPIO_CNF_OUT_PP)<<(4*2);
  GPIOC->BCR = (1<<1)|(1<<2);          // SDA/SCL low: no backfeed via pull-ups
  oled_on = 0;
}
static void oled_power_on(void){
  funDigitalWrite(PD2, FUN_LOW);
  Delay_Ms(50);
  i2c_init();
  oled_init();
  oled_on = 1;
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
static const short *note_seq;
static int note_idx, note_left;
static void queue_notes(const short *seq, int n){ note_seq=seq; note_idx=0; note_left=n; }
static short single_note;
static void play_press(int k, unsigned int total, int combo){
  static const int base[4] = {0,2,4,5};
  if(total % 25 == 0){
    const short *j = jingles[(total/25 - 1) % 6];
    int n=0; while(n<8 && j[n]) n++;
    queue_notes(j, n);
  } else if(total % 10 == 0){
    static const short two[2] = {784,1047};
    queue_notes(two, 2);
  } else {
    int idx = base[k] + (combo-1 > 6 ? 6 : combo-1);
    if(idx > 10) idx = 10;
    single_note = scale[idx];
    queue_notes(&single_note, 1);
  }
}
static void sound_step(void){
  if(note_left > 0){
    tone(note_seq[note_idx], 70);
    note_idx++; note_left--;
  }
}

static void enter_standby(void){
  // EXTI wake on key press: PA1(line1) PA2(line2) PD0(line0) PC3(line3), falling
  RCC->APB2PCENR |= RCC_AFIOEN;
  AFIO->EXTICR = (0b00<<(2*1)) | (0b00<<(2*2)) | (0b11<<(2*0)) | (0b10<<(2*3));
  EXTI->EVENR |= EXTI_Line0 | EXTI_Line1 | EXTI_Line2 | EXTI_Line3;
  EXTI->FTENR |= EXTI_Line0 | EXTI_Line1 | EXTI_Line2 | EXTI_Line3;
  PWR->CTLR |= PWR_CTLR_PDDS;
  PFIC->SCTLR |= (1<<2);
  __WFE();
  SystemInit();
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
  funDigitalWrite(PD4, FUN_LOW); // required for seamless switch
  funPinMode(PD3, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
  funDigitalWrite(PD3, FUN_LOW);
  funPinMode(PC0, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP); // onboard LED (silkscreen 2)
  funDigitalWrite(PC0, FUN_LOW);
  for(int i=0;i<4;i++) funPinMode(key_pins[i], GPIO_CNF_IN_PUPD);
  for(int i=0;i<4;i++) funDigitalWrite(key_pins[i], FUN_HIGH); // pull-up
  i2c_init();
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
        if(!oled_on) oled_power_on();
        press(k);
        combo = (idle < 14) ? combo + 1 : 1;
        idle = 0;
        unsigned int total = get_count(0)+get_count(1)+get_count(2)+get_count(3);
        play_press(k, total, combo);
      }
      prev[k] = v;
    }
    if(oled_on){
      step();
      oled_flush();
      sound_step();
    }
    {
      int all = !funDigitalRead(key_pins[0]) && !funDigitalRead(key_pins[1])
             && !funDigitalRead(key_pins[2]) && !funDigitalRead(key_pins[3]);
      static int hold;
      hold = all ? hold+1 : 0;
      if(hold > 60){
        if(!oled_on) oled_power_on();
        draw_write_screen();
        oled_flush();
        Delay_Ms(100);
        NVIC_SystemReset(); // boot flag already set -> write-wait mode
      }
    }
    idle++;
    if(oled_on && idle > 600) oled_power_off();
    if(!oled_on && idle > 900){
      enter_standby();
      funPinMode(PC0, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
      funDigitalWrite(PC0, FUN_LOW);
      idle = 0;
      for(int i=0;i<4;i++) prev[i] = 1;
    }
    Delay_Ms(16);
  }
}
