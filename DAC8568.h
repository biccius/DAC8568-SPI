/*
 * DAC8568.h
 *
 *  Created on: 11 gen 2018
 *      Author: Fabrizio
 */

#include "Arduino.h"


#ifndef DAC8568_H_
#define DAC8568_H_

#define MAX_SCALE		   	65535
#define	EXTERNAL_REFERENCE 	0
#define INTERNAL_REFERENCE 	1
#define SPI_FREQUENCY_HZ 	50000000
#define ASYNCHRONOUS_MODE 	0
#define SYNCHRONOUS_MODE  	1



class DAC8568
{
public:

	int16_t dac8568_diagnostic_value;

	DAC8568(byte syncPin, byte clrPin, byte ldacPin );
	virtual ~DAC8568();

	void init(bool REFERENCE_MODE, bool LDAC_MODE);

	void WriteSingleChannel(byte channel, int16_t data);
	void WriteAllChannels(int16_t data);

	void UpdateSingleChannel( byte channel,int16_t data);
	void UpdateAllChannels(  int16_t data);

	void WriteSingleChannelUpdateAll( byte channel, int16_t data);
	void WriteAllChannelsUpdateAll(   int16_t data);
	void WriteSingleChannelUpdateSingle( byte channel, int16_t data);
	void WriteAllChannelsUpdateAll_Broadcast( int16_t data);

	void SoftwareReset();

	void WriteClearCodeRegisterZero();
	void WriteClearCodeRegisterMid();
	void WriteClearCodeRegisterFS();
	void WriteLDAC(uint8_t channelsMask);
	void PowerDown_GND(uint8_t channelsMask);
	void PowerDown_100K_GND(uint8_t channelsMask);
	void PowerUp(uint8_t channelsMask);
	void PowerDown_1K_GND(byte channelsMask);
	void PowerDownInternalReference();
	void PowerUpInternalReference();
	void DAC8568Write(uint8_t prefix, uint8_t control, uint8_t address, int16_t data, uint8_t feature);
	void toggleLDAC();
	void chip_select(bool value);

	uint16_t DAC8568_VALUE[8];


private:

	uint8_t _syncPin;
	uint8_t _clrPin ;
	uint8_t _ldacPin;

	byte one;
	byte two;
	byte three;
	byte four;

	void print8bit(int x);
	byte MirroringBytes(byte num);


};

#endif /* DAC8568_H_ */
