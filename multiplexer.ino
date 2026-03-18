#define F_CPU 8000000
#define PRESCALER 8

uint8_t i = 0;

uint8_t segments[21] =
{       //    . g f e d c b a
  0x3F, // 0, 0 0 1 1 1 1 1 1
  0x06, // 1, 0 0 0 0 0 1 1 0
  0x5B, // 2, 0 1 0 1 1 0 1 1
  0x4F, // 3, 0 1 0 0 1 1 1 1
  0x66, // 4, 0 1 1 0 0 1 1 0
  0x6D, // 5, 0 1 1 0 1 1 0 1
  0x7D, // 6, 0 1 1 1 1 1 0 1
  0x07, // 7, 0 0 0 0 0 1 1 1
  0x7F, // 8, 0 1 1 1 1 1 1 1
  0x6F, // 9, 0 1 1 0 1 1 1 1
  0xBF, // 0. 1 0 1 1 1 1 1 1
  0x86, // 1. 1 0 0 0 0 1 1 0
  0xDB, // 2. 1 1 0 1 1 0 1 1
  0xCF, // 3. 1 1 0 0 1 1 1 1
  0xE6, // 4. 1 1 1 0 0 1 1 0
  0xED, // 5. 1 1 1 0 1 1 0 1
  0xFD, // 6. 1 1 1 1 1 1 0 1
  0x87, // 7. 1 0 0 0 0 1 1 1
  0xFF, // 8. 1 1 1 1 1 1 1 1
  0xEF, // 9. 1 1 1 0 1 1 1 1
  0x40, // -  0 1 0 0 0 0 0 0
};

void delayms(uint16_t ms)
{
  while (ms > 0)
  {
    delayus(1000);
    ms--;
  }
}

void delayus(uint16_t us)
{
  uint16_t start = TCNT1;

  while((uint16_t)(TCNT1 - start) < us)
  {}
}

bool wait_until(uint8_t state, uint8_t pin, uint16_t timeout)
{
  TCNT1 = 0;
  state <<= pin;
  while((PINB & (1 << pin)) != state)
  {
    if(TCNT1 >= timeout)
      return false;
  }

  return true;
}

uint16_t wait(uint8_t state, uint8_t pin)
{
  uint16_t timeout = 2000;
  TCNT1 = 0;
  state <<= pin;
  while((PINB & (1 << pin)) != state)
  {
    if(TCNT1 >= timeout) return;
  }

  return TCNT1;
}

uint64_t read_data()
{
  uint64_t x = 0;

  for(int i = 0; i < 40; i++)
  {
    wait(1, 1);
    uint16_t high = wait(0, 1);

    if(high > 50)
    {
      x <<= 1;
      x |= 1;
    }
    else if(high <= 50)
    {
      x <<= 1;
    }
  }

  return x;
}

void setup() {
  // put your setup code here, to run once:
  
  DDRD = 0xFF; // PORT D all output
  
  DDRC = 0x0F; // PORT C pins 0..3 output

  DDRB = 0; // PORT D all input

  TCCR1A = 0; // Use timer in normal mode
  TCCR1B = 2; // prescaler 8

  TCNT1 = 0; // set timer/counter value to 0

  PORTD = 0xFF; // PORT D all high
  PORTC = 0x0F; // PORT C 0..3 high

  PORTD = segments[0];
}

uint16_t counter = 1234;
int counterinc = 0;
int attempt = 0;
int temp = 0;
uint16_t multipliers[4] = {1, 10, 100, 1000};
uint8_t decimals[4] = {0, 10, 0, 0};

void loop() {
  // put your main code here, to run repeatedly:
  DDRB = 3; // B1 output
  PORTB = 0; // B1 LOW
  delayms(18);
  PORTB = 0;
  DDRB = 1; // B1 input

  uint64_t dhtData = 0;
  bool err = false;

  if(wait_until(0,1,60))
  {
    if(wait_until(1,1,100))
    {
      if(wait_until(0,1,100))
      {
        dhtData = read_data();
      } 
      else
      {
        counter = 0;
        err = true;
      }
    } 
    else
    {
      counter = 1;
      err = true;
    }
  } 
  else
  {
    counter = 2;
    err = true;
  }

  if(!err)
  {
    counter = 3;
    uint8_t byte0 = (dhtData >> 32) & 0xFF;
    uint8_t byte1 = (dhtData >> 24) & 0xFF;
    uint8_t byte2 = (dhtData >> 16) & 0xFF;
    uint8_t byte3 = (dhtData >> 8)  & 0xFF;
    uint8_t checksum = (byte0 + byte1 + byte2 + byte3) & 0xFF;

    if(checksum == (dhtData & 0xFF))
    {
      counter = 4;
      decimals[3] = 0;
      if((byte2 & 0x80) >> 7)
      {
        decimals[3] = 20;
        byte2 = byte2 & 0x7F;
      }
      temp = byte3 | (byte2 << 8);
    }
  }
  counterinc = 0;
  while(counterinc < 20000)
  {
    uint8_t index = i % 4;
    uint8_t digout = 8 >> index;

    uint16_t number = counter / multipliers[index];
    uint8_t dnumber = segments[(number % 10) + 10];

    PORTC = 0xFF; // shut down all digits before updating segments
    PORTD = dnumber; // update segments
    PORTC = ~digout; // put desired digit back on

    counterinc++;
    i++;

    delayus(10);
  }
  /*
  counterinc = 0;
  while(counterinc < 20000)
  {
    uint8_t index = i % 4;
    uint8_t digout = 8 >> index;

    uint16_t number = (attempt * 100) / multipliers[index];
    uint8_t dnumber = segments[(number % 10) + 10];

    PORTC = 0xFF; // shut down all digits before updating segments
    PORTD = dnumber; // update segments
    PORTC = ~digout; // put desired digit back on

    counterinc++;
    i++;

    delayus(10);
  }*/
  counterinc = 0;
  while(counterinc < 20000)
  {
    uint8_t index = i % 4;
    uint8_t digout = 8 >> index;

    uint16_t number = temp / multipliers[index];
    uint8_t dnumber = segments[(number % 10) + decimals[index]];

    PORTC = 0xFF; // shut down all digits before updating segments
    PORTD = dnumber; // update segments
    PORTC = ~digout; // put desired digit back on

    counterinc++;
    i++;

    delayus(10);
  }
  attempt++;
}
