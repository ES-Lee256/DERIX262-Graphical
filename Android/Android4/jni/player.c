/* SPDX-License-Identifier: GPL-3.0-or-later
 * DERIX262 based on PlayRix by BSPAL, SDLPAL Team 2004-2019.
 * Android port, Esric Lee, 2026-12-18. OPL3 via Nuked OPL3.
 */
#include <jni.h>
#include <string.h>
#include "opl3.h"
typedef uint8_t BYTE;
typedef uint16_t WORD;
typedef uint32_t DWORD;
static opl3_chip chip;
static int reconstructing;

#define OPL3_EXTREG_BASE    0x100
#define OPL3_4OP_REGISTER   0x104
#define OPL3_MODE_REGISTER  0x105

#define calcFNum() ((dbOriginalFreq + (dbOriginalFreq / freq_offset)) / (opl_freq * (1.0/(1u<<(20-iNewBlock)))))

#define NEWBLOCK_LIMIT  32

typedef unsigned char U8;
typedef unsigned short U16;

U8 iFMReg[32];        /* The original values of OPL registers Ax and Bx */
U8 iTweakedFMReg[32]; /* The modified values of OPL registers Ax and Bx */
int    percussion;        /* Is the OPL chip worked at percussion mode? */

/************************************************************/
typedef WORD word;
typedef BYTE byte;
typedef DWORD dword;
typedef struct {BYTE v[14];} ADDT;
DWORD filelen = 0;
static DWORD I = 0;
BYTE buf_addr[32767] = {0};  /* rix files' buffer */
WORD buffer[300] = {0};
WORD mus_block = 0;
WORD ins_block = 0;
const byte adflag[18] = {0,0,0,1,1,1,0,0,0,1,1,1,0,0,0,1,1,1};
const byte reg_data[18] = {0,1,2,3,4,5,8,9,10,11,12,13,16,17,18,19,20,21};
const byte ad_C0_offs[18] = {0,1,2,0,1,2,3,4,5,3,4,5,6,7,8,6,7,8};
const byte modify[28] = {0,3,1,4,2,5,6,9,7,10,8,11,12,15,13,16,14,17,12,\
								 15,16,0,14,0,17,0,13,0};
const byte bd_reg_data[124] = {\
				0x00,0x00,0x00,0x00,0x00,0x00,0x10,0x08,0x04,0x02,0x01,\
				0x00,0x01,0x01,0x03,0x0F,0x05,0x00,0x01,0x03,0x0F,0x00,\
				0x00,0x00,0x01,0x00,0x00,0x01,0x01,0x0F,0x07,0x00,0x02,\
				0x04,0x00,0x00,0x00,0x01,0x00,0x00,0x00,0x00,0x00,0x0A,\
				0x04,0x00,0x08,0x0C,0x0B,0x00,0x00,0x00,0x01,0x00,0x00,\
				0x00,0x00,0x0D,0x04,0x00,0x06,0x0F,0x00,0x00,0x00,0x00,\
				0x01,0x00,0x00,0x0C,0x00,0x0F,0x0B,0x00,0x08,0x05,0x00,\
				0x00,0x00,0x00,0x00,0x00,0x00,0x04,0x00,0x0F,0x0B,0x00,\
				0x07,0x05,0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x01,0x00,\
				0x0F,0x0B,0x00,0x05,0x05,0x00,0x00,0x00,0x00,0x00,0x00,\
				0x00,0x01,0x00,0x0F,0x0B,0x00,0x07,0x05,0x00,0x00,0x00,\
				0x00,0x00,0x00};
BYTE for40reg[18] = {0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,\
							0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F,0x7F};
WORD a0b0_data2[11] = {0};
BYTE a0b0_data3[18] = {0};
BYTE a0b0_data4[18] = {0};
BYTE a0b0_data5[96] = {0};
BYTE addrs_head[96] = {0};
BYTE rix_stereo = 0;
ADDT reg_bufs[18] = {0};
WORD mus_time = 0x4268;

BYTE music_on = 0;
BYTE pause_flag = 0;
WORD insbuf[28] = {0};
WORD band = 0;
BYTE band_low = 0;
WORD e0_reg_flag = 0;
BYTE bd_modify = 0;
WORD music_pass = 0;

WORD displace[11] = {0};
long delayLeft = 0;
int channel_on[11];
int channel_vol[11];

/************************************************************/
/*      prototype of functions                              */
/************************************************************/
#define ad_08_reg() ad_bop(8,0)    /**/
void chn_toogle(WORD);             /**/

void ad_20_reg(WORD);              /**/
void ad_40_reg(WORD);              /**/
void ad_60_reg(WORD);              /**/
void ad_80_reg(WORD);              /**/
void ad_a0b0_reg(WORD);            /**/
void ad_a0b0l_reg(WORD,WORD,WORD); /**/
void ad_bd_reg();                  /**/
void ad_bop(WORD,WORD);                     /**/
void ad_bopw(WORD,WORD);                    /*Real ad_bop*/
int TweakFMReg(double freq_offset, double opl_freq, int reg, int val, U8 iFMReg[32], U8 iTweakedFMReg[32]);
void ad_C0_reg(WORD);              /**/
void ad_E0_reg(WORD);              /**/
word ad_initial();                 /**/

void crc_trans(WORD,WORD);         /**/
void data_initial();               /* done */
void ins_to_reg(WORD,WORD*,WORD);  /**/
void music_ctrl();                 /**/
void prepare_a0b0(WORD,WORD);      /**/
void rix_90_pro(WORD);             /**/
void rix_A0_pro(WORD,WORD);        /**/
void rix_B0_pro(WORD,WORD);        /**/
void rix_B0_pro_w(WORD,WORD);      /**/
void rix_C0_pro(WORD,WORD);        /**/
void rix_get_ins();                /**/
word rix_proc();                   /**/
void switch_ad_bd(WORD);           /**/
dword strm_and_fr(WORD);               /* done */

/************************************************************/
/*                                                          */

/************************************************************/
void chn_toogle(WORD channel)
{
	if (channel_on[channel] == 1)
	{
		channel_on[channel] = 0;
        if(rix_stereo || channel<9) switch_ad_bd(channel);
		if(rix_stereo || channel<9) rix_B0_pro_w(channel,0);
	}
	else{
		channel_on[channel] = 1;
		if(rix_stereo || channel<9) rix_B0_pro_w(channel,channel_vol[channel]);
	}

}
/*----------------------------------------------------------*/

void data_initial()
{
	
	rix_stereo = buf_addr[2];
	mus_block = (buf_addr[0x0D]<<8)+buf_addr[0x0C];
	ins_block = (buf_addr[0x09]<<8)+buf_addr[0x08];
	I = mus_block+1;
	if(rix_stereo != 0)
	{
		ad_a0b0_reg(6);
		ad_a0b0_reg(7);
		ad_a0b0_reg(8);
		ad_a0b0l_reg(8,0x18,0);
		ad_a0b0l_reg(7,0x1F,0);
	}
	bd_modify = 0;
	ad_bd_reg();

	band = 0; music_on = 1;
}
/*----------------------------------------------------------*/
word ad_initial()
{
  register word i,j,k = 0;
  for(i=0;i<25;i++) crc_trans(i,i*4);
  for(i=0;i<8;i++)
  for(j=0;j<12;j++)
  {
	 a0b0_data5[k] = i;
	 addrs_head[k] = j;
	 k++;
  }
  ad_bd_reg();
  ad_08_reg();
  for(i=0;i<9;i++) ad_a0b0_reg(i);
  e0_reg_flag = 0x20;
  for(i=0;i<18;i++) ad_bop(0xE0+reg_data[i],0);
  ad_bop(1,e0_reg_flag);

  ad_bopw(OPL3_MODE_REGISTER, 1);
  ad_bopw(OPL3_4OP_REGISTER, 0);

  return 1;
}
/*----------------------------------------------------------*/
void crc_trans(WORD index,WORD v)
{
	register word i;
	dword res; word low;
	res = strm_and_fr(v);
	low = res;
	buffer[index*12] = (low+4)>>3;
	for(i=1;i<=11;i++)
	{
		res *= 1.06;
		buffer[index*12+i] = (res+4)>>3;
	}
}
/*----------------------------------------------------------*/
void ad_bop(WORD reg,WORD value)
{

	long group = reg >> 4;
	int iRegister = 0;

	if (group == 0xC)
	{
		if ((reg & 0xF) <= 5 || !percussion)
		{
			ad_bopw(reg, value | 0x10);                    /* Lower channels goes to left */
			ad_bopw(reg | OPL3_EXTREG_BASE, value | 0x20); /* Higher channels goes to right */
		}
		else
		{
			ad_bopw(reg, value | 0x30);                    /* Percussion channels goes to both */
		}
	}
	else
	{
		ad_bopw(reg, value);                               /* Write the original OPL data */
		if (reg != (OPL3_4OP_REGISTER  & 0xFF) &&
			reg != (OPL3_MODE_REGISTER & 0xFF) &&               /* 0x104 & 0x105 has special meanings in OPL3 */
			group != 0xA && group != 0xB &&                     /* Group 0xA & 0xB are the key to harmonic effect */
			(!percussion || (group & 0x1) == 0x0))              /* For groups 0x2-0x9 and 0xE-0xF, percussion channels */
		{                                                       /* resides in odd-group registers. */
		ad_bopw(reg | OPL3_EXTREG_BASE, value);        /* Write the same data into counterpart registers */
		}
	}

	if (reg == 0xBD)
	{
		/* // Bit 5 in register 0xBD controls whether percussion mode is enabled */
		percussion = ((value & 0x20) != 0);
	}
	else if ((group == 0xA || group == 0xB) && ((reg & 0xF) <= 5 || !percussion))
	{
		/* This is a register we're interested in */
		if (TweakFMReg(384, 49716, reg, value, iFMReg, iTweakedFMReg))
		{
			/* We need to adjust the upper/lower bits
			// If current reg is within [0xA0, 0xA8], we should write to [0x1B0, 0x1B8]
			// If current reg is within [0xB0, 0xB8], we should write to [0x1A0, 0x1A8] */
			iRegister = (reg | OPL3_EXTREG_BASE) + ((reg >> 4 == 0xA) ? 0x10 : -0x10);
			ad_bopw(iRegister, iTweakedFMReg[iRegister & 0x1F]);
		}

		/* Now write to the counterpart with a possibly modified value */
		ad_bopw(reg | OPL3_EXTREG_BASE, iTweakedFMReg[reg & 0x1F]);
	}
}
int TweakFMReg(double freq_offset, double opl_freq, int reg, int val, U8 iFMReg[32], U8 iTweakedFMReg[32])
{
	int iRegister = reg & 0x1F;
	int iChannel = reg & 0xF;

	U8 iBlock = 0, iNewBlock = 0;
	U16 iFNum = 0, iNewFNum = 0;
	double dbOriginalFreq = 0;
	double dbNewFNum = 0;

	unsigned char iNewB0Value = 0;

	/* printf("freq_offset = %#f \n", freq_offset);
	printf("iFNum = %#f \n", iFNum);
	printf("dbOriginalFreq = %#lX \n", dbOriginalFreq);
	printf("dbNewFNum = %#lX \n", dbNewFNum);
	printf("iFMReg[32] = %#lX \n", iFMReg[32]);
	printf("iTweakedFMReg[32] = %#lX \n\n", iTweakedFMReg[32]);*/

	/* Remember the FM state, so that the harmonic effect can access */
	/* previously assigned register values. */
	iFMReg[iRegister] = val;

	iBlock = (iFMReg[iChannel | 0x10] >> 2) & 0x07, iNewBlock = iBlock;
	iFNum = ((iFMReg[iChannel | 0x10] & 0x03) << 8) | iFMReg[iChannel];
	dbOriginalFreq = opl_freq * (double)iFNum * (1.0/(1u<<(20-iBlock)));
	dbNewFNum = calcFNum();	/* Adjust the frequency and calculate the new FNum */

	/* Make sure it's in range for the OPL chip */
	if (dbNewFNum > 1023 - NEWBLOCK_LIMIT) {
		/* It's too high, so move up one block (octave) and recalculate */

		if (iNewBlock > 6) {
			/* Uh oh, we're already at the highest octave!
			//				AdPlug_LogWrite("OPL WARN: FNum %d/B#%d would need block 8+ after being transposed (new FNum is %d)\n",
			//					iFNum, iBlock, (int)dbNewFNum);
			// The best we can do here is to just play the same note out of the second OPL, so at least it shouldn't
			// sound *too* bad (hopefully it will just miss out on the nice harmonic.) */
			iNewBlock = iBlock;
			iNewFNum = iFNum;
		}
		else {
			iNewBlock++;
			iNewFNum = (U16)calcFNum();
		}
	}
	else if (dbNewFNum < 0 + NEWBLOCK_LIMIT) {
		/* It's too low, so move down one block (octave) and recalculate */

		if (iNewBlock == 0) {
			/* Uh oh, we're already at the lowest octave!

			//				AdPlug_LogWrite("OPL WARN: FNum %d/B#%d would need block -1 after being transposed (new FNum is %d)!\n",
			//					iFNum, iBlock, (int)dbNewFNum);
			// The best we can do here is to just play the same note out of the second OPL, so at least it shouldn't
			// sound *too* bad (hopefully it will just miss out on the nice harmonic.) */
			iNewBlock = iBlock;
			iNewFNum = iFNum;
		}
		else {
			iNewBlock--;
			iNewFNum = (U16)calcFNum();
		}
	}
	else {
		/* Original calculation is within range, use that */
		iNewFNum = (U16)dbNewFNum;
	}

	/* Sanity check */
	if (iNewFNum > 1023) {
		/* Uh oh, the new FNum is still out of range! (This shouldn't happen)
		//AdPlug_LogWrite("OPL ERR: Original note (FNum %d/B#%d is still out of range after change to FNum %d/B#%d!\n",
		//	iFNum, iBlock, iNewFNum, iNewBlock);
		// The best we can do here is to just play the same note out of the second OPL, so at least it shouldn't
		// sound *too* bad (hopefully it will just miss out on the nice harmonic.) */
		iNewBlock = iBlock;
		iNewFNum = iFNum;
	}

	if (reg >= 0xB0 && reg <= 0xB8) {
		/* Overwrite the supplied value with the new F-Number and Block. */
		iTweakedFMReg[iRegister] = (val & ~0x1F) | (iNewBlock << 2) | ((iNewFNum >> 8) & 0x03);

		if (iTweakedFMReg[iChannel] != (iNewFNum & 0xFF)) {
			/* Need to write out low bits */
			iTweakedFMReg[iChannel] = iNewFNum & 0xFF;
			return 1;
		}
	}
	else if (reg >= 0xA0 && reg <= 0xA8) {
		/* Overwrite the supplied value with the new F-Number. */
		iTweakedFMReg[iRegister] = iNewFNum & 0xFF;

		/* See if we need to update the block number, which is stored in a different register */
		iNewB0Value = (iFMReg[iChannel | 0x10] & ~0x1F) | (iNewBlock << 2) | ((iNewFNum >> 8) & 0x03);
		if ((iNewB0Value & 0x20) && /* but only update if there's a note currently playing (otherwise we can just wait */
			(iTweakedFMReg[iChannel | 0x10] != iNewB0Value)   /* until the next noteon and update it then) */
			) {
			/*AdPlug_LogWrite("OPL INFO: CH%d - FNum %d/B#%d -> FNum %d/B#%d == keyon register update!\n",
			//	iChannel, iFNum, iBlock, iNewFNum, iNewBlock);
			// The note is already playing, so we need to adjust the upper bits too */
			iTweakedFMReg[iChannel | 0x10] = iNewB0Value;
			return 1;
		} /* else the note is not playing, the upper bits will be set when the note is next played */
	} /* if (register 0xB0 or 0xA0) */

	return 0;
}
void ad_bopw(WORD reg,WORD value) {
    /* Key-off must survive at least one envelope clock before key-on.
       During a seek no PCM is generated, so rebuild state without queuing
       the entire history into the chip's finite write buffer. */
    if(reconstructing) OPL3_WriteReg(&chip,reg,(BYTE)value);
    else OPL3_WriteRegBuffered(&chip,reg,(BYTE)value);
}
word rix_proc()
{
	byte ctrl = 0;
	if(music_on == 0||pause_flag == 1) return 0;
	band = 0;
	while(I<filelen && buf_addr[I] != 0x80)
	{
		band_low = buf_addr[I-1];
		ctrl = buf_addr[I]; I+=2;
		/* Some melodic files contain a stray A9. There is no voice 10. */
        if(ctrl>=0x90 && ctrl<0xD0 && (ctrl&15)>(rix_stereo?10:8))
            continue;
        switch(ctrl&0xF0)
		{
			case 0x90:  rix_get_ins(); rix_90_pro(ctrl&0x0F); break;
			case 0xA0:  rix_A0_pro(ctrl&0x0F,((word)band_low)<<6); break;
			case 0xB0:  rix_B0_pro(ctrl&0x0F,band_low); break;
			case 0xC0:  switch_ad_bd(ctrl&0x0F);
							if(band_low != 0 && channel_on[ctrl&15]) rix_C0_pro(ctrl&0x0F,band_low);
							break;
			default:    band = ((WORD)ctrl<<8)+band_low; break;
		}
		if(band != 0) return band;
	}
	music_ctrl();
	if(music_pass == 0) return 0;
	else if(music_pass != 0xFFFF) music_pass--;
	 I = mus_block+1;
	band = 0; music_on = 1;
	return 0;
}
/*--------------------------------------------------------------*/
void rix_get_ins()
{
	memcpy(insbuf,(&buf_addr[ins_block])+(band_low<<6),56);
}
/*--------------------------------------------------------------*/
void rix_90_pro(WORD ctrl_l)
{
	if(rix_stereo == 0 || ctrl_l < 6)
	{
		ins_to_reg(modify[ctrl_l*2],insbuf,insbuf[26]);
		ins_to_reg(modify[ctrl_l*2+1],insbuf+13,insbuf[27]);
		return;
	}
	else if(ctrl_l > 6)
		{
			ins_to_reg(modify[ctrl_l*2+6],insbuf,insbuf[26]);
			return;
		}
		else
		{
			ins_to_reg(12,insbuf,insbuf[26]);
			ins_to_reg(15,insbuf+13,insbuf[27]);
			return;
		}
}
/*--------------------------------------------------------------*/
void rix_A0_pro(WORD ctrl_l,WORD index)
{
	if(rix_stereo == 0 || ctrl_l <= 6)
	{
		prepare_a0b0(ctrl_l,index>0x3FFF?0x3FFF:index);
		ad_a0b0l_reg(ctrl_l,a0b0_data3[ctrl_l],a0b0_data4[ctrl_l]);
	}
	else return;
}
/*--------------------------------------------------------------*/
void prepare_a0b0(word index,word v)  /* important !*/
{
    long res = ((long)v-0x2000)*0x19/0x2000;
    long sgn=(res<0?-1:0);
    a0b0_data2[index]=sgn;
    displace[index]=(sgn>=0?(24*res):(576-(-res-1)*24));
}
/*--------------------------------------------------------------*/
void ad_a0b0l_reg(WORD index,WORD p2,WORD p3)
{
	WORD data; word i = p2+a0b0_data2[index];
	a0b0_data4[index] = p3;
	a0b0_data3[index] = p2;
	i = ((short)i<=0x5F?i:0x5F);
	i = ((short)i>=0?i:0);
	data = buffer[addrs_head[i]+displace[index]/2];
	ad_bop(0xA0+index,data);
	data = a0b0_data5[i]*4+(p3<1?0:0x20)+((data>>8)&3);
	ad_bop(0xB0+index,data);
}
/*--------------------------------------------------------------*/
void rix_B0_pro_w(WORD ctrl_l,WORD index)
{
	register int temp = 0;
	if(rix_stereo == 0 || ctrl_l < 6) temp = modify[ctrl_l*2+1];
	else
	{
		temp = ctrl_l > 6?ctrl_l*2:ctrl_l*2+1;
		temp = modify[temp+6];
	}
	for40reg[temp] = index>0x7F?0x7F:index;
	ad_40_reg(temp);
}
/*--------------------------------------------------------------*/
void rix_B0_pro(WORD ctrl_l,WORD index)
{
	channel_vol[ctrl_l] = index;
	if(channel_on[ctrl_l] == 1)
	{
		rix_B0_pro_w(ctrl_l, index);
	}
}
/*--------------------------------------------------------------*/
void rix_C0_pro(WORD ctrl_l,WORD index)
{
	register word i = index>=12?index-12:0;
	if(ctrl_l < 6 || rix_stereo == 0)
	{
		ad_a0b0l_reg(ctrl_l,i,1);
		return;
	}
	else
	{
		if(ctrl_l != 6)
		{
			if(ctrl_l == 8)
			{
				ad_a0b0l_reg(ctrl_l,i,0);
				ad_a0b0l_reg(7,i+7,0);
			}
		}
		else ad_a0b0l_reg(ctrl_l,i,0);
		bd_modify |= bd_reg_data[ctrl_l];
		ad_bd_reg();
		return;
	}
}
/*--------------------------------------------------------------*/
void switch_ad_bd(WORD index)
{

	if(rix_stereo == 0 || index < 6) ad_a0b0l_reg(index,a0b0_data3[index],0);
	else
	{
		bd_modify &= (~bd_reg_data[index]),
		ad_bd_reg();
	}
}
/*--------------------------------------------------------------*/
void ins_to_reg(WORD index,WORD* insb,WORD value)
{
	register word i;
	for(i=0;i<13;i++) reg_bufs[index].v[i] = insb[i];
	reg_bufs[index].v[13] = value&3;
	ad_bd_reg(),ad_08_reg(),
	ad_40_reg(index),ad_C0_reg(index),ad_60_reg(index),
	ad_80_reg(index),ad_20_reg(index),ad_E0_reg(index);
}
/*--------------------------------------------------------------*/
void ad_E0_reg(WORD index)
{
	WORD data = e0_reg_flag == 0?0:(reg_bufs[index].v[13]&3);
	ad_bop(0xE0+reg_data[index],data);
}
/*--------------------------------------------------------------*/
void ad_20_reg(WORD index)
{
	WORD data = (reg_bufs[index].v[9] < 1?0:0x80);
	data += (reg_bufs[index].v[10] < 1?0:0x40);
	data += (reg_bufs[index].v[5] < 1?0:0x20);
	data += (reg_bufs[index].v[11] < 1?0:0x10);
	data += (reg_bufs[index].v[1]&0x0F);
	ad_bop(0x20+reg_data[index],data);
}
/*--------------------------------------------------------------*/
void ad_80_reg(WORD index)
{
	WORD data = (reg_bufs[index].v[7]&0x0F),temp = reg_bufs[index].v[4];
	data |= (temp << 4);
	ad_bop(0x80+reg_data[index],data);
}
/*--------------------------------------------------------------*/
void ad_60_reg(WORD index)
{
	WORD data = reg_bufs[index].v[6]&0x0F,temp = reg_bufs[index].v[3];
	data |= (temp << 4);
	ad_bop(0x60+reg_data[index],data);
}
/*--------------------------------------------------------------*/
void ad_C0_reg(WORD index)
{
	WORD data = reg_bufs[index].v[2];
	if(adflag[index] == 1) return;
	data *= 2,
	data |= (reg_bufs[index].v[12] < 1?1:0);
	ad_bop(0xC0+ad_C0_offs[index],data);
}
/*--------------------------------------------------------------*/
void ad_40_reg(WORD index)
{
	DWORD res = 0;
	WORD data = 0,temp = reg_bufs[index].v[0];
	data = 0x3F - (0x3F & reg_bufs[index].v[8]),
	data *= for40reg[index],
	data *= 2,
	data += 0x7F,
	res = data;
	data = res/0xFE,
	data -= 0x3F,
	data = -data,
	data |= temp<<6;
	ad_bop(0x40+reg_data[index],data);
}
/*--------------------------------------------------------------*/
void ad_bd_reg()
{
	WORD data = rix_stereo < 1? 0:0x20;
	data |= bd_modify;
	ad_bop(0xBD,data);
}
/*--------------------------------------------------------------*/
void ad_a0b0_reg(word index)
{
	ad_bop(0xA0+index,0);
	ad_bop(0xB0+index,0);
}
/*--------------------------------------------------------------*/
void music_ctrl()
{
	register int i;
	music_on = 0;
	for(i=0;i<(rix_stereo?11:9);i++)
	switch_ad_bd(i);

}
/*----------------------------------------------------------------------*/
DWORD strm_and_fr(WORD parm)
{
	return ((DWORD)parm*6+10000)*0.27461678223;
}
#define DEFAULT_DIV 0x4268
#define CLEAR(a) memset(&(a),0,sizeof(a))
static WORD get16(BYTE *p) { return p[0] | ((WORD)p[1]<<8); }

static int validRix(BYTE *p, WORD size)
{
    WORD pos, bank;
    BYTE op;
    if(size<16 || size>32767 || get16(p)!=0x55AA) return 0;
    bank=get16(p+8);
    pos=get16(p+12);
    if(pos<14 || pos>=size-1) return 0;
    for(++pos; pos<size; pos+=2) {
        op=p[pos];
        if(op==0x80) return 1;
        if((op&0xF0)==0x90 && bank+64UL*p[pos-1]+56>size) return 0;
    }
    return 1; /* physical EOF is also a safe terminator */
}

static void startSong(void)
{
    int n;
    CLEAR(iFMReg); CLEAR(iTweakedFMReg); CLEAR(reg_bufs);
    CLEAR(a0b0_data2); CLEAR(a0b0_data3); CLEAR(a0b0_data4);
    CLEAR(displace);
    memset(for40reg,127,sizeof(for40reg));
    percussion=bd_modify=rix_stereo=pause_flag=0;
    delayLeft=0;
    music_pass=0;
    ad_bopw(OPL3_MODE_REGISTER,1);
    ad_initial();
    data_initial();
    for(n=0;n<11;n++) {
        channel_vol[n]=127;
        if(!channel_on[n] && (rix_stereo || n<9)) rix_B0_pro_w(n,0);
    }
}

static void advanceTick(void)
{
    WORD d;
    if(!music_on || pause_flag) return;
    while(delayLeft<=0) {
        d=rix_proc();
        if(!d) return;
        delayLeft+=d;
    }
    delayLeft-=14;
}


static int ticks,total,frames;
static double fraction;
static void resetTo(int target,int mask) {
    reconstructing=1;
    OPL3_Reset(&chip,48000);
    for(int k=0;k<11;k++)channel_on[k]=(mask>>k)&1;
    startSong(); frames=0; fraction=0;
    ticks=target<total?target:total-1;
    if(ticks<0)ticks=0;
    long left=ticks?(ticks-1)*14L+1:0;
    while(left>0) {
        WORD d=rix_proc();
        if(!d)break;
        if(d>=left){ delayLeft=(long)d-left-13; break; }
        left-=d;
    }
    reconstructing=0;
}
#define JNI(name) Java_net_esriclee_derix_Engine_##name
JNIEXPORT jint JNICALL JNI(load)(JNIEnv* env,jclass cl,jbyteArray data,jint mask) {
    int n=(*env)->GetArrayLength(env,data); total=0;
    if(n<16||n>32767)return 0;
    (*env)->GetByteArrayRegion(env,data,0,n,(jbyte*)buf_addr);
    if(!validRix(buf_addr,n))return 0;
    filelen=n;
    DWORD sum=0;
    for(int j=get16(buf_addr+12)+1;j<n && buf_addr[j]!=128;j+=2)
        if(buf_addr[j]<144||buf_addr[j]>=208)sum+=get16(buf_addr+j-1);
    total=(sum+13)/14;
    if(total)resetTo(0,mask);
    return total;
}
JNIEXPORT void JNICALL JNI(seek)(JNIEnv* e,jclass c,jint t,jint mask){if(total)resetTo(t,mask);}
JNIEXPORT jint JNICALL JNI(render)(JNIEnv* e,jclass c,jshortArray out,jint div,jint mask,jintArray status){
    short pcm[1920]; int used=0; jint values[13];
    if(!total||div<8500||div>65500||(*e)->GetArrayLength(e,out)<1920||(*e)->GetArrayLength(e,status)<13)return 0;
    for(int k=0;k<11;k++)if(channel_on[k]!=((mask>>k)&1))chn_toogle(k);
    while(used<960){
        if(!frames) {
            if(ticks>=total)break;
            advanceTick();ticks++;
            fraction+=48000.0*div/1193182.0;
            frames=(int)fraction;fraction-=frames;
        }
        int n=frames<960-used?frames:960-used;
        OPL3_GenerateStream(&chip,pcm+2*used,n);
        frames-=n; used+=n;
    }
    values[0]=ticks;values[1]=rix_stereo;
    for(int k=0;k<11;k++)values[k+2]=channel_vol[k];
    if(!mask)memset(pcm,0,sizeof pcm);
    (*e)->SetIntArrayRegion(e,status,0,13,values);
    (*e)->SetShortArrayRegion(e,out,0,2*used,pcm);
    return 2*used;
}
