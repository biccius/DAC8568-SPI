/*
 * DAC8568.cpp
 *
 *  Created on: 11 gen 2018
 *      Author: Fabrizio
 */

#include "DAC8568.h"
#include "Arduino.h"
#include "TurboSPI.h"


inline void digitalWriteDirect(int pin, boolean val)
{
  if(val) g_APinDescription[pin].pPort -> PIO_SODR = g_APinDescription[pin].ulPin;
  else    g_APinDescription[pin].pPort -> PIO_CODR = g_APinDescription[pin].ulPin;
}




byte DAC8568::MirroringBytes(byte num)
{

    int i=7; //size of unsigned char -1, on most machine is 8bits
    unsigned char j=0;
    unsigned char temp=0;

    while(i>=0)
    {
    	temp |= ((num>>j)&1)<< i;
    	i--;
    	j++;
    }
    return(temp);
}


void DAC8568::toggleLDAC()
{
	//delayMicroseconds(1);
	//digitalWriteDirect(_ldacPin, LOW);
	//delayMicroseconds(1);
	// digitalWriteDirect(_ldacPin, HIGH);
	digitalWriteDirect(_ldacPin, LOW);
	digitalWriteDirect(_ldacPin, HIGH);
}

void DAC8568::chip_select(bool value)
{
	if (value)  digitalWriteDirect(_syncPin, LOW);
	else 		digitalWriteDirect(_syncPin, HIGH);
}


/************************************************************************
 * 					 W R I T E ( 0000 )
 * 					 Input Registers
 *************************************************************************/


void DAC8568::WriteSingleChannel(byte channel, int16_t data)
{
	// Write to selected DAC register

	//channel = constrain(channel,0,7);
	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0000, channel, data, 0b0000);
}

void DAC8568::WriteAllChannels(int16_t data)
{
	// Broadcast mode
    // Write to all DAC channels

	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0000, 0b1111, data, 0b0000);
}


/************************************************************************
 * 					U P D A T E ( 0001 )
 * 					Output registers
 *************************************************************************/

void DAC8568::UpdateSingleChannel( byte channel,int16_t data)
{
    // Update single DAC channel

	//channel = constrain(channel,0,7);
	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0001, channel, data, 0b0000);
}

void DAC8568::UpdateAllChannels(  int16_t data)
{
	// Broadcast mode
    // Update all DAC channels

	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0001, 0b1111, data, 0b0000);
}


/************************************************************************
 * 					 W R I T E / U P D A T E S  ( 0010 )
 * 					 Input and Output Registers
 *************************************************************************/

//  Write to Selected DAC Input Register and Update All DAC Registers **********

void DAC8568::WriteSingleChannelUpdateAll( byte channel, int16_t data)
{
	// Write to DAC input register Ch X and update all DAC registers (SW LDAC)

	//channel = constrain(channel,0,7);
	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0010, channel, data, 0b0000);
}


void DAC8568::WriteAllChannelsUpdateAll(   int16_t data)
{
	// Broadcast mode
	// Write to all DAC input registers and update all DAC registers (SW LDAC)

	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0010, 0b1111, data, 0b0000);
}


/************************************************************************
 * 					 W R I T E / U P D A T E S - single ( 0011 )
 * 					 Single Channel Register
 *************************************************************************/
// Write to Selected DAC Input Register and Update Respective DAC Register

void DAC8568::WriteSingleChannelUpdateSingle( byte channel, int16_t data)
{
	// Write to DAC input register Ch x and update DAC register Ch x

	//channel = constrain(channel,0,7);
	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0011, channel, data, 0b0000);
}


void DAC8568::WriteAllChannelsUpdateAll_Broadcast( int16_t data)
{
	// Broadcast mode
	// Write to all DAC input registers and update all DAC registers (SW LDAC)

	//data = constrain(data,0,MAX_SCALE);
	DAC8568Write(0b0000, 0b0011, 0b1111, data, 0b0000);
}



/************************************************************************
 * 					 C L E A R ( 0101 )
 * 					 Input and Output Registers
 *************************************************************************/

/* Clear Code Register Mode values:
 0 clears to 0x0000 (zero scale) = 0 volts out
 1 clears to 0x8000 (mid-scale) = half scale voltage out
 2 clears to 0xFFFF (full scale) = full voltage out
 3 clears to no operation (ignores ~clr pin) */

void DAC8568::WriteClearCodeRegisterZero()
{   // Write to clear code register;
	// clear to zero scale

	DAC8568Write(0b0000, 0b0101, 0b0000, 0b0000000000000000, 0b0000);
}

void DAC8568::WriteClearCodeRegisterMid()
{   // Write to clear code register;
	// clear to midscale

	DAC8568Write(0b0000, 0b0101, 0b0000, 0b0000000000000000, 0b0001);
}

void DAC8568::WriteClearCodeRegisterFS()
{   // Write to clear code register;
	// clear to fullscale

	DAC8568Write(0b0000, 0b0101, 0b0000, 0b0000000000000000, 0b0010);
}


DAC8568::DAC8568(byte syncPin, byte clrPin, byte ldacPin )
{
	// TODO Auto-generated constructor stub
	_syncPin = syncPin;
	_clrPin  = clrPin;
	_ldacPin = ldacPin;
	dac8568_diagnostic_value = 0;
	one 	 = 0;
	two 	 = 0;
	three 	 = 0;
	four 	 = 0;

	digitalWrite ( _syncPin , HIGH );

	for (int t=0;t<8;t++) DAC8568_VALUE[t] = 0;	// azzera il contatore in comune a tutti i canali


}

DAC8568::~DAC8568()
{
	// TODO Auto-generated destructor stub
}


// ***************************************************************************************
// 						POWER UP/DOWN (0100)
// ***************************************************************************************


void DAC8568::PowerUp(byte channelsMask)
{
	// Power-up DAC A, B, C, D, E, F, G, H
	// by setting H G F E D C B A respective bit to '1'

	channelsMask = MirroringBytes(channelsMask);
	unsigned int function =  (channelsMask & 0x0F);
	unsigned int data = 0b0000000000000000 | (channelsMask >> 4);

	//unsigned int modeChE_H = channelsMask >> 4;	// <-- da provare!
	//byte chA_D = 0x0F & channelsMask;				// <-- da provare!

	DAC8568Write(0b0000, 0b0100, 0b0000, data, function);
}

void DAC8568::PowerDown_1K_GND(byte channelsMask)
{
	// Power-down DAC A, B, C, D, E, F, G, H, 1k to
	// GND by setting respective bit to '1'

	channelsMask = MirroringBytes(channelsMask);
	unsigned int function = (channelsMask & 0x0F);
	unsigned int data = 0b0000000000010000 | (channelsMask >> 4);
	DAC8568Write(0b0000, 0b0100, 0b0000, data, function);
}

void DAC8568::PowerDown_100K_GND(byte channelsMask)
{
	// Power-down DAC A, B, C, D, E, F, G, H, 100k to
	// GND by setting respective bit to '1'

	channelsMask = MirroringBytes(channelsMask);
	unsigned int function =  (channelsMask & 0x0F);
	unsigned int data = 0b0000000000100000 | (channelsMask >> 4);
	DAC8568Write(0b0000, 0b0100, 0b0000, data, function);
}


void DAC8568::PowerDown_GND(byte channelsMask)
{
	// Power-down DAC A, B, C, D, E, F, G, H, High-Z to
	// GND by setting respective bit to '1'

	channelsMask = MirroringBytes(channelsMask);
	unsigned int function =  (channelsMask & 0x0F);
	unsigned int data = 0b0000000000110000 | (channelsMask >> 4);
	DAC8568Write(0b0000, 0b0100, 0b0000, data, function);
}





void DAC8568::PowerUpInternalReference()
{

	// Power up internal reference - static mode; see Table 2
	// (NOTE: When all DACs power down, the reference powers down; when any DAC powers up,
	// the reference powers up)
	DAC8568Write(0b0000,0b1000,0b0000,0b0000000000000000, 0b0001);
}

void DAC8568::PowerDownInternalReference()
{

	// Power down internal reference - static mode  (default),
	//	must use external reference to operate
	// device; see Table 3
	DAC8568Write(0b0000,0b1000,0b0000,0b0000000000000000, 0b0000);
}

/************************************************************************
 * 					 R E S E T   ( 0111 )
 *************************************************************************/


void DAC8568::SoftwareReset()
{
	// Software reset (power-on reset)

	DAC8568Write(0b0000, 0b0111, 0b0000, 0b0000000000000000, 0b0000);
}

/************************************************************************
 * 					 L D A C  ( 0110 )
 *************************************************************************/

void DAC8568::WriteLDAC(byte channelsMask)
{
	// Write to LDAC register. Default setting of these bits
	// is '0'. If bit is set to '1', the LDAC pin is overridden.
	// See the LDAC Functionality section for details.

	channelsMask = MirroringBytes(channelsMask);
	unsigned int function = 0x0F & channelsMask;
	unsigned int data = 0b0000000000000000 | (channelsMask >> 4);

	// _channelsN = channelsMask;					// <-- da provare
	// unsigned int chE_H = channelsMask >> 4;		// <-- da provare
	// byte chA_D = 0x0F & channelsMask;			// <-- da provare

	DAC8568Write(0b0000, 0b0110, 0b0000, data, function);
}




void DAC8568::init(bool REFERENCE_MODE, bool LDAC_MODE)
{
	  pinMode (_syncPin,  OUTPUT);
	  pinMode (_ldacPin,  OUTPUT);
	  pinMode (_clrPin,  OUTPUT);


	//  SPI.begin(BOARD_SPI_DEFAULT_SS);
	//  SPI.beginTransaction(SPISettings(SPI_FREQUENCY_HZ, MSBFIRST, SPI_MODE1));

	  DMA_SPI.Begin();
	  DMA_SPI.Init(2);  // <-- 50 Mhz


	  digitalWriteDirect(_ldacPin, LOW);	// synchronous mode

	  if (REFERENCE_MODE == INTERNAL_REFERENCE)
	  {
		  PowerUpInternalReference();
	  }
	  else if(REFERENCE_MODE == EXTERNAL_REFERENCE)
	  {
		  PowerDownInternalReference();
	  }

	  PowerUp ( 0b11111111 );

	  WriteClearCodeRegisterZero();

	  digitalWriteDirect(_clrPin,  HIGH);
	  digitalWriteDirect(_clrPin,  LOW);	// clear register
	  digitalWriteDirect(_clrPin,  HIGH);

	  WriteLDAC( 0b00000000 ); // 0 : pin LDDAC , 1 : SYN pin

	  if (LDAC_MODE == SYNCHRONOUS_MODE)
	  {
		  digitalWriteDirect(_ldacPin, LOW);  // LDAC to GND
	  }
	  else if (LDAC_MODE == ASYNCHRONOUS_MODE)
	  {
		  digitalWriteDirect(_ldacPin, HIGH); // LDAC high
	  }
}



void DAC8568::DAC8568Write(byte prefix, byte control, byte address, int16_t data, byte feature)
{

	// ppppcccc aaaadddd dddddddd ddddffff
	// ABCDEFGH IJKLMNOP QRSTUVZA BCDEFGHI

	// prefix = 0000ABCD
	// control = 0000EFGH
    // address = 0000IJKL
	// data = MNOPQRST UVZABCDE
	// feature = 0000FGHI


	//one   = control;
	//two   = address << 4 | data >> 12; //4 address bits and 4 MSBs of data
	//three = data >> 4; // middle 8 bits of data
	//four  = (0xF0 & (data << 4) >> 8) | feature;


		one   = (prefix & 0x0F) << 4 | (control & 0x0F); //ok
		two   = (address & 0x0F) << 4 | (data & 0xF000) >> 12; //ok
		three = (data & 0x0FF0) >> 4; // middle 8 bits of data
		four  = (0xF & data ) << 4  | (feature & 0xF);



	#if DEBUG_DAC8568
	  print8bit(one);
	  print8bit(two);
	  print8bit (three);
	  print8bit (four);
	  Serial.println();
	#endif


	  DMA_SPI.changeSPIpolarity(2, SPI_CSR_CPOL);

	  digitalWriteDirect(_syncPin, LOW);
	  DMA_SPI.Send(one);
	  DMA_SPI.Send(two);
	  DMA_SPI.Send(three);
	  DMA_SPI.Send(four);
	  digitalWriteDirect(_syncPin, HIGH);

	  #if RS232_DEBUG
		  if (address == 0)
		  {
			  Serial.print(data,DEC); 	Serial.print(" --> ");
			  Serial.print(one,BIN); 	Serial.print(" ");
			  Serial.print(two,BIN); 	Serial.print(" ");
			  Serial.print(three,BIN); 	Serial.print(" ");
			  Serial.print(four,BIN); 	Serial.println();
		  }
	  #endif

}


