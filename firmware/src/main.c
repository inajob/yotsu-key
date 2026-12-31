#include "ch32fun.h"
int main(void){
  SystemInit();
  funGpioInitAll();
  funPinMode(PC0, GPIO_Speed_10MHz | GPIO_CNF_OUT_PP);
  while(1){
    funDigitalWrite(PC0, FUN_HIGH);
    Delay_Ms(250);
    funDigitalWrite(PC0, FUN_LOW);
    Delay_Ms(250);
  }
}
