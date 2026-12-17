/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Modified by Esric Lee on 2026-12-17 for Windows: GUI, playlists and seeking. */
/************************************************************/
/*                                                          */
/*     DERIX262 IS AN OPEN SOURCE RIX PLAYER BASED ON       */
/*     THE C SOURCE OF PLAYRIX BY BSPAL.                    */
/*     SDLPAL TEAM, 2004-2019                               */
/*                                                          */
/************************************************************/

/*
// DERIX262 is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/



/* Windows 3.1 port. Compile as C, Windows application, Large model. */
#ifndef WINVER
#define WINVER 0x030a
#endif
#include <windows.h>
#include <commdlg.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

static void writePort(WORD portNo, WORD v)
{
    asm mov dx,portNo
    asm mov ax,v
    asm out dx,al
}
static BYTE readPort(WORD portNo)
{
    BYTE result=0;
    asm mov dx,portNo
    asm in al,dx
    asm mov result,al
    return result;
}
/* DERIX262 Win16 adaptation, GPL v3 or later. See DERIX262.C. */
#define OPL3_EXTREG_BASE    0x100
#define OPL3_4OP_REGISTER   0x104
#define OPL3_MODE_REGISTER  0x105

#define calcFNum() ((dbOriginalFreq + (dbOriginalFreq / freq_offset)) / (opl_freq * pow(2.0, iNewBlock - 20)))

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
static BYTE FAR *buf_addr = NULL;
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
word ad_test();                    /**/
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
	dbOriginalFreq = opl_freq * (double)iFNum * pow(2.0, iBlock - 20);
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
static BYTE shadow[512],touched[512];
static int rebuilding;
void ad_bopw(WORD reg,WORD value)
{
	register int i;
	WORD base_port = 0x388 + ((reg >> 7) & 0x2);
	if(rebuilding) {
        shadow[reg]=(BYTE)value;
        touched[reg]=1;
        return;
    }
    writePort(base_port,reg);
	for(i=0;i<6;i++)
	readPort(base_port);
	writePort(base_port + 1,value);
	for(i=0;i<35;i++)
	readPort(base_port);
}
/*------------------------------------------------------*/
word ad_test()   /* Test the SoundCard */
{
	unsigned char result1 = 0,result2 = 0;
	register short i;
	ad_bop(0x04,0x60);
	ad_bop(0x04,0x80);
	result1 = readPort(0x388);
	ad_bop(0x02,0xFF);
	ad_bop(0x04,0x21);
	for(i=0;i<0xC8;i++) readPort(0x388);
	result2 = readPort(0x388);
	ad_bop(0x04,0x60);
	ad_bop(0x04,0x80);
	if((result1&0xE0) != 0) return 0;
	if((result2&0xE0) != 0xC0) return 0;
	return 1;
}
/*--------------------------------------------------------------*/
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
							if(band_low != 0) rix_C0_pro(ctrl&0x0F,band_low);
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
	i = ((signed)i<=0x5F?i:0x5F);
	i = ((signed)i>=0?i:0);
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
    music_pass=0x388;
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

/* Release voices without losing the notes to resume. */
static void holdNotes(int hold)
{
    int n;
    if(!music_on || pause_flag==hold) return;
    pause_flag=hold;
    for(n=0;n<(rix_stereo?6:9);n++)
        if(a0b0_data4[n]) {
            ad_a0b0l_reg(n,a0b0_data3[n],!hold);
            a0b0_data4[n]=1;
        }
    if(rix_stereo) ad_bop(0xBD,0x20 | (hold?0:bd_modify));
}


#define OPENFILE 101
#define PLAYBTN 102
#define STOPBTN 103
#define RESTART 104
#define SLOWER 105
#define NORMAL 106
#define FASTER 107
#define ALLON 108
#define HELPBTN 109
#define FIRSTCH 110
#define WIDE 544
#define TALL 424
#define PREVBTN 121
#define NEXTBTN 122
#define ADDFILE 123
#define DELFILE 124
#define LOADLIST 125
#define SAVELIST 126
#define TRACKS 127
#define ABOUTBTN 128
#define ABOUTLABEL "关于"
#define LIMIT 512
static HWND listBox;
static char *songs[LIMIT];
static int countSongs,current=-1,drag,dragX;
static DWORD totalTicks,position;
static char *extra[]={"上一首","下一首","添加","移除","导入","导出"};
#define PANEL RGB(192,192,192)
#define INK RGB(0,0,0)
#define PAPER RGB(255,255,255)
#define NIGHT RGB(0,0,64)
#define AQUA RGB(0,255,255)
#define TEAL RGB(0,128,128)
#define GRAY RGB(128,128,128)
#define LIME RGB(0,255,0)
static HWND mainWin;
static HINSTANCE appInst;
static char title[260]="请选择 RIX 乐曲或导入列表";
static char keys[]="1234567890-";
static DWORD stamp,credit,paintTime;
static int owned,modal;
static HBRUSH face;
static char *labels[]={"打开","播放","停止","重播","-","100%","+","全部开启","帮助"};
static int running(void) { return music_on && !pause_flag; }

static void refresh(void)
{
    int k;
    InvalidateRect(mainWin,NULL,FALSE);
    for(k=OPENFILE;k<FIRSTCH+11;k++)
        InvalidateRect(GetDlgItem(mainWin,k),NULL,FALSE);
}
static void silence(void)
{
    int n;
    if(owned) {
        music_ctrl();
        for(n=0;n<9;n++) {
            ad_bopw(0xB0+n,0);
            ad_bopw(0x1B0+n,0);
        }
        ad_bopw(0xBD,0);
        ad_bopw(OPL3_MODE_REGISTER,0);
        owned=0;
    }
    music_on=pause_flag=0;
}
static void showInfo(char *heading,char *s)
{
    int was=running();
    if(was) holdNotes(1);
    modal=1;
    MessageBox(mainWin,s,heading,MB_OK|MB_ICONINFORMATION);
    modal=0;
    if(was) holdNotes(0);
    stamp=timeGetTime();
}
static void notice(char *s)
{
    showInfo("DERIX262",s);
}
static void beginPlay(void)
{
    silence();
    if(!ad_test()) {
        notice("未检测到声卡响应，请检查 OPL3 仿真及 388h 端口。");
        return;
    }
    owned=1;
    startSong();
    if(countSongs>1) music_pass=0;
    credit=position=0;
    stamp=timeGetTime();
}
static HGLOBAL songBlock;

static void releaseSong(void)
{
    if(songBlock) {
        GlobalUnlock(songBlock);
        GlobalFree(songBlock);
        songBlock=0;
    }
    buf_addr=NULL;
    filelen=0;
}

/* Each logical tick consumes 14 RIX delay units. */
static DWORD durationTicks(BYTE *p,WORD size)
{
    WORD j;
    DWORD sum=0;
    for(j=get16(p+12)+1;j<size && p[j]!=0x80;j+=2)
        if(p[j]<0x90 || p[j]>=0xD0) sum+=get16(p+j-1);
    return (sum+13)/14;
}

static void seekTo(DWORD tick)
{
    int j,paused=!running();
    DWORD left;
    WORD d;
    if(!totalTicks) return;
    if(tick>=totalTicks) tick=totalTicks-1;
    if(!owned) {
        beginPlay();
        if(!owned) return;
    }
    music_ctrl();
    CLEAR(touched);
    rebuilding=1;
    startSong();
    if(countSongs>1) music_pass=0;
    left=tick?(tick-1)*14UL+1:0;
    while(left) {
        d=rix_proc();
        if(!d) break;
        if(d>=left) {delayLeft=(long)d-(long)left-13L;break;}
        left-=d;
    }
    if(paused) holdNotes(1);
    rebuilding=0;
    /* Restore timbre and pitch before key-on and drum triggers. */
    ad_bopw(0x105,1);
    ad_bopw(0x104,0);
    for(j=0;j<512;j++)
        if(touched[j] && (j&0xF0)!=0xB0) ad_bopw(j,shadow[j]);
    for(j=0;j<512;j++)
        if(touched[j] && (j&0xF0)==0xB0) ad_bopw(j,shadow[j]);
    position=tick;
    credit=0;
    stamp=timeGetTime();
    refresh();
}

static int loadSong(char *name)
{
    FILE *f;
    long len;
    BYTE *data;
    HGLOBAL block;
    int ok=0;
    char *p,*base;
    f=fopen(name,"rb");
    if(!f) return 0;
    len=-1;
    if(!fseek(f,0,SEEK_END)) len=ftell(f);
    if(len<16 || len>32767L) {
        fclose(f);
        return 0;
    }
    rewind(f);
    block=GlobalAlloc(GMEM_MOVEABLE,(DWORD)len);
    data=block?(BYTE *)GlobalLock(block):NULL;
    if(data) {
        ok=fread(data,1,(WORD)len,f)==(WORD)len && validRix(data,(WORD)len);
        if(ok && !durationTicks(data,(WORD)len)) ok=0;
        if(ok) {
            silence();
            releaseSong();
            songBlock=block;
            buf_addr=data;
            block=0;
            filelen=len;
            base=name;
            for(p=name;*p;p=AnsiNext(p))
                if(*p=='\\' || *p==':') base=p+1;
            lstrcpy(title,base);
            position=0;
            totalTicks=durationTicks(data,(WORD)len);
            rix_stereo=data[2];
            CLEAR(channel_vol);
        }
        if(block) GlobalUnlock(block);
    }
    if(block) GlobalFree(block);
    fclose(f);
    return ok;
}

static char *pending[LIMIT];
static int pendingCount;
static char selection[4096];

static char *leaf(char *p)
{
    char *q=p;
    for(;*p;p=AnsiNext(p))
        if(*p=='\\' || *p=='/' || *p==':') q=p+1;
    return q;
}
static int extension(char *p,char *ext)
{
    int n=lstrlen(p);
    return n>=4 && !lstrcmpi(p+n-4,ext);
}
static void discardPending(void)
{
    while(pendingCount) free(pending[--pendingCount]);
}
static int stage(char *dir,char *name)
{
    char path[260],full[260],*copy;
    if(pendingCount>=LIMIT || !extension(name,".rix")) return 0;
    path[0]=0;
    if(name[0]!='\\' && name[0]!='/' && name[1]!=':') lstrcpy(path,dir);
    if(lstrlen(path)+lstrlen(name)>=260) return 0;
    lstrcat(path,name);
    if(!_fullpath(full,path,sizeof(full))) return 0;
    copy=malloc(lstrlen(full)+1);
    if(!copy) return 0;
    pending[pendingCount++]=lstrcpy(copy,full);
    return 1;
}
static int readList(char *name)
{
    char dir[260],line[264],*p;
    int n,ok=1;
    FILE *f;
    if(!_fullpath(dir,name,sizeof(dir))) return 0;
    *leaf(dir)=0;
    f=fopen(name,"rt");
    if(!f) return 0;
    while(fgets(line,sizeof(line),f)) {
        p=line;
        while(*p==' ' || *p=='\t') p++;
        n=lstrlen(p);
        while(n && (BYTE)p[n-1]<=32) p[--n]=0;
        if(n && !stage(dir,p)) {ok=0;break;}
    }
    if(ferror(f)) ok=0;
    fclose(f);
    return ok && pendingCount;
}
static int writeList(char *name)
{
    char dir[260],*p;
    int k,ok=1;
    FILE *f;
    if(!extension(name,".lst") || !_fullpath(dir,name,sizeof(dir))) return 0;
    *leaf(dir)=0;
    f=fopen(name,"wt");
    if(!f) return 0;
    for(k=0;k<countSongs;k++) {
        p=songs[k];
        if(!strnicmp(p,dir,lstrlen(dir)) && leaf(p)==p+lstrlen(dir)) p=leaf(p);
        if(fputs(p,f)==EOF || fputc('\n',f)==EOF) {ok=0;break;}
    }
    if(fclose(f)) ok=0;
    return ok;
}
static void clearQueue(void)
{
    while(countSongs) free(songs[--countSongs]);
    current=-1;
}
static void showQueue(void)
{
    int k;
    char line[280];
    SendMessage(listBox,WM_SETREDRAW,FALSE,0);
    SendMessage(listBox,LB_RESETCONTENT,0,0);
    for(k=0;k<countSongs;k++) {
        wsprintf(line,"%c %03d   %s",k==current?'>':' ',k+1,leaf(songs[k]));
        if(SendMessage(listBox,LB_ADDSTRING,0,(LPARAM)(LPSTR)line)<0) break;
    }
    SendMessage(listBox,LB_SETCURSEL,current,0);
    SendMessage(listBox,WM_SETREDRAW,TRUE,0);
    InvalidateRect(listBox,NULL,TRUE);
    if(k<countSongs) notice("列表框内存不足，部分曲目无法显示。");
}
static void playIndex(int index,int step)
{
    int k;
    if(!countSongs) return;
    for(k=0;k<countSongs;k++) {
        index=(index+countSongs)%countSongs;
        if(loadSong(songs[index])) {
            current=index;
            beginPlay();
            showQueue();
            refresh();
            return;
        }
        index+=step;
    }
    silence();
    notice("列表中没有可播放的 RIX 文件，请检查路径和文件内容。");
    refresh();
}
static void commitQueue(int append)
{
    int k,first=-1;
    if(!pendingCount || (append && countSongs+pendingCount>LIMIT)) {
        notice("列表为空或超过 512 首。");
        return;
    }
    if(!append || !countSongs) {
        for(k=0;k<pendingCount;k++)
            if(loadSong(pending[k])) {first=k;break;}
        if(first<0) {notice("未找到有效的 RIX 乐曲，原列表已保留。");return;}
        clearQueue();
        current=first;
    }
    for(k=0;k<pendingCount;k++) songs[countSongs++]=pending[k];
    pendingCount=0;
    if(first>=0) beginPlay();
    else if(countSongs>1) music_pass=0;
    showQueue();
}
static void removeItem(void)
{
    int k=(int)SendMessage(listBox,LB_GETCURSEL,0,0),j;
    if(k<0 || k>=countSongs) return;
    free(songs[k]);
    countSongs--;
    for(j=k;j<countSongs;j++) songs[j]=songs[j+1];
    if(current==k) {
        silence();
        releaseSong();
        totalTicks=position=0;
        current=-1;
        lstrcpy(title,"请选择 RIX 乐曲或导入列表");
        if(countSongs) {playIndex(k,1);if(current>=0) return;}
    } else if(current>k) current--;
    if(countSongs==1) music_pass=0x388;
    showQueue();
}
/* Win 3.1 returns directory and DOS short names separated by spaces. */
static int readSelection(char *path,int offset)
{
    char dir[260],*p;
    if(offset<2 || path[offset-1]!=' ') return stage("",path);
    if(offset>=258) return 0;
    path[offset-1]=0;
    lstrcpy(dir,path);
    if(dir[offset-2]!='\\') lstrcat(dir,"\\");
    p=strtok(path+offset," ");
    while(p) {
        if(!stage(dir,p)) return 0;
        p=strtok(NULL," ");
    }
    return pendingCount!=0;
}
static void browse(int mode)
{
    OPENFILENAME ofn;
    int was=running(),chosen,save=mode==SAVELIST,list=save || mode==LOADLIST;
    if(save && !countSongs) {notice("请先添加乐曲。");return;}
    if(was) holdNotes(1);
    CLEAR(ofn);
    selection[0]=0;
    ofn.lStructSize=sizeof(ofn);
    ofn.hwndOwner=mainWin;
    ofn.lpstrFilter=list?"播放列表 (*.LST)\0*.LST\0\0":"音乐文件 (*.RIX)\0*.RIX\0\0";
    ofn.lpstrFile=selection;
    ofn.nMaxFile=sizeof(selection);
    ofn.lpstrDefExt=list?"lst":"rix";
    ofn.Flags=OFN_PATHMUSTEXIST|OFN_HIDEREADONLY|OFN_NOCHANGEDIR|
        (save?OFN_OVERWRITEPROMPT:OFN_FILEMUSTEXIST);
    if(!list) ofn.Flags|=OFN_ALLOWMULTISELECT;
    modal=1;
    chosen=save?GetSaveFileName(&ofn):GetOpenFileName(&ofn);
    modal=0;
    if(chosen) {
        if(save) {
            if(!writeList(selection)) notice("无法保存列表，请检查 .LST 扩展名和磁盘空间。");
        } else {
            if(list?readList(selection):readSelection(selection,ofn.nFileOffset))
                commitQueue(mode==ADDFILE);
            else notice("读取失败。请检查路径、列表格式及 512 首上限。");
            discardPending();
        }
    } else if(CommDlgExtendedError()) notice("文件对话框出错，请减少一次选择的文件数。");
    if(was && pause_flag) holdNotes(0);
    stamp=timeGetTime();
}

static void toggleChannel(int k)
{
    if(owned) chn_toogle(k);
    else channel_on[k]=!channel_on[k];
}
static void command(int id)
{
    int n;
    if(modal || drag) return;
    switch(id) {
    case OPENFILE: case ADDFILE: case LOADLIST: case SAVELIST: browse(id); break;
    case PREVBTN: playIndex(current-1,-1);break;
    case NEXTBTN: playIndex(current+1,1);break;
    case DELFILE: removeItem();break;
    case TRACKS:
        n=(int)SendMessage(listBox,LB_GETCURSEL,0,0);
        if(n>=0) playIndex(n,1);
        break;
    case PLAYBTN:
        if(!filelen && countSongs) playIndex(0,1);
        else if(!filelen) browse(OPENFILE);
        else if(!music_on) beginPlay();
        else {holdNotes(!pause_flag);stamp=timeGetTime();}
        break;
    case STOPBTN: silence();position=0;break;
    case RESTART: if(filelen) beginPlay(); else browse(OPENFILE);break;
    case SLOWER: if(mus_time<=65485U) mus_time+=50;break;
    case NORMAL: mus_time=DEFAULT_DIV;break;
    case FASTER: if(mus_time>DEFAULT_DIV/2+50) mus_time-=50;break;
    case ALLON: for(n=0;n<11;n++) if(!channel_on[n]) toggleChannel(n);
        break;
    case ABOUTBTN:
        showInfo("关于 DERIX",
                 "本项目基于 GitHub 上的开源项目 DERIX262 构建。\n"
                 "https://github.com/PalMusicFan/DERIX262\n\n"
                 "作者：Esric Lee\n"
                 "制作日期：2026年12月17日");
        break;
    case HELPBTN:
        notice("DERIX 中文版    OPL3 环绕声\n"
               "Ctrl+O 打开或多选    Ctrl+A 添加\n"
               "Ctrl+L 导入列表    Ctrl+S 导出列表\n"
               "双击曲名播放    左右方向键切歌\n"
               "单曲循环或按列表顺序循环，拖动进度条定位\n"
               "空格 / K 播放暂停    P 暂停    C 继续\n"
               "S 停止    Home 重播    Esc 退出\n"
               "1 至 9、0、减号切换声道    退格全部开启\n"
               "小键盘加减调速    Ctrl+0 原速\n"
               "SDLPal Team / BSPAL / AdPlug   GPL v3+");
        break;
    default:
        if(id>=FIRSTCH && id<FIRSTCH+11) toggleChannel(id-FIRSTCH);
    }
    refresh();
}

/* Accumulate PIT clocks in thousandths, retaining fractional ticks.
   Yield between polls so other Windows tasks can run. */
static void pump(void)
{
    static int lastVol[11];
    DWORD now=timeGetTime(),delta=now-stamp,period;
    RECT r;
    int n;
    stamp=now;
    if(delta>250) delta=250;
    if(drag) return;
    credit+=delta*1193182UL;
    period=mus_time*1000UL;
    while(credit>=period && music_on) {
        credit-=period;
        if(position>=totalTicks) {
            if(countSongs>1) {playIndex(current+1,1);return;}
            position=0;
        } else position++;
        advanceTick();
    }
    if(!music_on) {if(countSongs>1) playIndex(current+1,1);else {silence();refresh();}return;}
    if(now-paintTime>=100) {
        paintTime=now;
        SetRect(&r,12,12,WIDE-12,85);
        InvalidateRect(mainWin,&r,FALSE);
        for(n=0;n<11;n++) if(lastVol[n]!=channel_vol[n]) {
            lastVol[n]=channel_vol[n];
            InvalidateRect(GetDlgItem(mainWin,FIRSTCH+n),NULL,FALSE);
        }
    }
}

static void box(HDC dc,int x,int y,int w,int h,COLORREF color)
{
    RECT r;
    HBRUSH b=CreateSolidBrush(color);
    SetRect(&r,x,y,x+w,y+h);
    FillRect(dc,&r,b);
    DeleteObject(b);
}
static void caption(HDC dc,int x,int y,int w,int h,char *s,COLORREF color)
{
    RECT r;
    SetRect(&r,x,y,x+w,y+h);
    SetBkMode(dc,TRANSPARENT);
    SetTextColor(dc,color);
    DrawText(dc,s,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER|DT_NOPREFIX);
}
static void iconDraw(HDC dc,int id,int x,int y)
{
    int k;
    switch(id) {
    case OPENFILE:
        box(dc,x-11,y-7,22,15,INK);
        box(dc,x-11,y-10,10,4,INK);
        box(dc,x-10,y-6,20,13,RGB(255,255,0));
        box(dc,x-9,y-3,18,2,RGB(128,128,0));break;
    case STOPBTN: box(dc,x-8,y-8,16,16,RGB(128,0,0));break;
    case PLAYBTN:
        if(running()) {
            box(dc,x-8,y-9,6,18,NIGHT);
            box(dc,x+2,y-9,6,18,NIGHT);
        } else for(k=0;k<10;k++)
            box(dc,x-7+2*k,y-9+k,2,19-2*k,RGB(0,128,0));
        break;
    case RESTART:
        box(dc,x-10,y-9,3,19,NIGHT);
        for(k=0;k<10;k++) box(dc,x+8-k*3/2,y-9+k,2,19-2*k,NIGHT);
        break;
    }
}
static void buttonFace(HDC dc,int id,int w,int h,int down,int focus)
{
    int d=down?2:0,n=id-FIRSTCH,k;
    char s[24];
    RECT r;
    COLORREF hi=down?GRAY:PAPER,lo=down?PAPER:GRAY;
    box(dc,0,0,w,h,INK);
    box(dc,1,1,w-2,h-2,hi);
    box(dc,3,3,w-4,h-4,lo);
    box(dc,3,3,w-6,h-6,PANEL);
    if(id==ABOUTBTN) {
        caption(dc,d,d,w,h,ABOUTLABEL,NIGHT);
    } else if(id>=PREVBTN) {
        caption(dc,d,d,w,h,extra[id-PREVBTN],NIGHT);
    } else if(n>=0) {
        int on=channel_on[n],vol=channel_vol[n];
        int active=filelen && (rix_stereo || n<9);
        wsprintf(s,"%d",n+1);
        caption(dc,d,4+d,w,18,s,INK);
        box(dc,6+d,24+d,w-12,38,NIGHT);
        for(k=0;k<7;k++)
            box(dc,9+d,56+d-k*5,w-18,3,
                active && on && running() && vol*7>k*127?(k>=5?RGB(255,255,0):LIME):TEAL);
        wsprintf(s,"%d",vol);
        caption(dc,d,63+d,w,18,active?s:"--",INK);
        box(dc,5+d,83+d,w-10,19,on?TEAL:RGB(128,0,0));
        caption(dc,5+d,83+d,w-10,19,on?"开":"关",PAPER);
        s[0]=keys[n];s[1]=0;
        caption(dc,d,103+d,w,19,s,NIGHT);
    } else if(id<=RESTART) {
        iconDraw(dc,id,w/2+d,18+d);
        caption(dc,d,30+d,w,21,id==PLAYBTN && running()?"暂停":labels[id-OPENFILE],INK);
    } else caption(dc,d,d,w,h,labels[id-OPENFILE],INK);
    if(focus) {
        SetRect(&r,4,4,w-4,h-4);
        DrawFocusRect(dc,&r);
    }
}
static void drawControl(LPDRAWITEMSTRUCT item)
{
    int w=item->rcItem.right,h=item->rcItem.bottom;
    HDC mem=CreateCompatibleDC(item->hDC);
    HBITMAP bitmap=CreateCompatibleBitmap(item->hDC,w,h),old;
    if(mem && bitmap) {
        old=SelectObject(mem,bitmap);
        buttonFace(mem,item->CtlID,w,h,item->itemState&ODS_SELECTED,item->itemState&ODS_FOCUS);
        BitBlt(item->hDC,0,0,w,h,mem,0,0,SRCCOPY);
        SelectObject(mem,old);
    } else buttonFace(item->hDC,item->CtlID,w,h,0,0);
    if(bitmap) DeleteObject(bitmap);
    if(mem) DeleteDC(mem);
}
static void panel(HDC dc)
{
    char s[96];
    int x=drag?dragX:totalTicks?(int)(500.0*position/totalTicks):0;
    DWORD sec=(DWORD)((drag?totalTicks*(double)x/500.0:position)*DEFAULT_DIV/1193182.0);
    DWORD end=(DWORD)((double)totalTicks*DEFAULT_DIV/1193182.0);
    box(dc,12,12,520,72,NIGHT);
    caption(dc,18,15,350,25,title,PAPER);
    wsprintf(s,"%02lu:%02lu / %02lu:%02lu",sec/60,sec%60,end/60,end%60);
    caption(dc,372,15,150,25,s,AQUA);
    caption(dc,17,41,110,23,!filelen?"就绪":!music_on?"已停止":pause_flag?"已暂停":"播放中",LIME);
    caption(dc,129,41,190,23,!filelen?"OPL3  /  388h":rix_stereo?"OPL3 节奏模式":"OPL3 旋律模式",AQUA);
    wsprintf(s,"%d.%d%%", (int)(DEFAULT_DIV*1000UL/mus_time/10),
             (int)(DEFAULT_DIV*1000UL/mus_time%10));
    caption(dc,325,41,100,23,s,PAPER);
    caption(dc,425,41,100,23,"环绕声",AQUA);
    box(dc,22,69,500,6,TEAL);
    if(totalTicks) {
        if(x) box(dc,22,69,x,6,AQUA);
        box(dc,18+x,65,9,14,PAPER);
        box(dc,21+x,67,3,10,TEAL);
    }
    caption(dc,305,91,125,22,"速度",NIGHT);
    caption(dc,12,150,422,23,"声道音量    0 - 127     单击切换静音",NIGHT);
    wsprintf(s,"%s   %d / %d",countSongs>1?"顺序循环":"单曲循环",current+1,countSongs);
    box(dc,12,304,172,28,PANEL);
    caption(dc,12,304,172,28,s,NIGHT);
}
static int makeButton(int id,int x,int y,int w,int h)
{
    char s[24];
    if(id==ABOUTBTN) lstrcpy(s,ABOUTLABEL);
    else if(id>=PREVBTN) lstrcpy(s,extra[id-PREVBTN]);
    else if(id>=FIRSTCH) wsprintf(s,"声道 %d",id-FIRSTCH+1);
    else lstrcpy(s,labels[id-OPENFILE]);
    return CreateWindow("BUTTON",s,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,
          x,y,w,h,mainWin,(HMENU)id,appInst,NULL)!=NULL;
}
static int controls(void)
{
    int k;
    for(k=0;k<4;k++) if(!makeButton(OPENFILE+k,12+72*k,92,68,56)) return 0;
    if(!makeButton(SLOWER,303,114,33,34) ||
       !makeButton(NORMAL,338,114,61,34) ||
       !makeButton(FASTER,401,114,33,34) ||
       !makeButton(ALLON,444,92,88,27) ||
       !makeButton(HELPBTN,444,121,88,27) ||
       !makeButton(ABOUTBTN,444,150,88,23)) return 0;
    for(k=0;k<11;k++) if(!makeButton(FIRSTCH+k,12+k*47,174,45,126)) return 0;
    if(!makeButton(PREVBTN,186,304,61,28) ||
       !makeButton(NEXTBTN,249,304,61,28) ||
       !makeButton(ADDFILE,312,304,46,28) ||
       !makeButton(DELFILE,360,304,42,28) ||
       !makeButton(LOADLIST,404,304,64,28) ||
       !makeButton(SAVELIST,470,304,64,28)) return 0;
    listBox=CreateWindow("LISTBOX","",WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_BORDER|
        WS_VSCROLL|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,12,336,520,78,
        mainWin,(HMENU)TRACKS,appInst,NULL);
    return listBox!=NULL;
}

static int shortcut(MSG *m)
{
    int key=m->wParam,id=0,scan=(int)(HIWORD(m->lParam)&255);
    int repeat=(HIWORD(m->lParam)&0x4000)!=0;
    HWND target;
    if(GetKeyState(VK_CONTROL)<0) {
        if(key=='O') id=OPENFILE;
        if(key=='A') id=ADDFILE;
        if(key=='L') id=LOADLIST;
        if(key=='S') id=SAVELIST;
        if(key=='0') id=NORMAL;
    } else if(key==VK_TAB) {
        target=GetNextDlgTabItem(mainWin,GetFocus()==mainWin?NULL:GetFocus(),
                                 GetKeyState(VK_SHIFT)<0);
        if(target) SetFocus(target);
        return 1;
    } else if(key==VK_RETURN && m->hwnd!=mainWin) {
        id=GetDlgCtrlID(m->hwnd);
    } else if(key==VK_ESCAPE) {
        SendMessage(mainWin,WM_CLOSE,0,0);
        return 1;
    } else if(key==VK_SPACE || key=='K') id=PLAYBTN;
    else if(key=='P') {if(running()) id=PLAYBTN;else return 1;}
    else if(key=='C') {if(pause_flag) id=PLAYBTN;else return 1;}
    else if(key=='S') id=STOPBTN;
    else if(key==VK_LEFT) id=PREVBTN;
    else if(key==VK_RIGHT) id=NEXTBTN;
    else if(key==VK_DELETE && m->hwnd==listBox) id=DELFILE;
    else if(key==VK_HOME) id=RESTART;
    else if(key==VK_F1) id=HELPBTN;
    else if(key==VK_ADD || scan==0x4E) id=FASTER;
    else if(key==VK_SUBTRACT || scan==0x4A) id=SLOWER;
    else if(key==VK_BACK) id=ALLON;
    else if(scan>=2 && scan<=12) id=FIRSTCH+scan-2;
    if(!id) return 0;
    if(!repeat || id==SLOWER || id==FASTER) command(id);
    return 1;
}
long FAR PASCAL _export PlayerProc(HWND wnd,UINT msg,WPARAM wp,LPARAM lp)
{
    PAINTSTRUCT ps;
    HDC dc;
    switch(msg) {
    case WM_LBUTTONDOWN:
        if(!totalTicks || HIWORD(lp)<62 || HIWORD(lp)>83 ||
           LOWORD(lp)<16 || LOWORD(lp)>528) break;
        drag=running()?2:1;
        if(drag==2) holdNotes(1);
        SetCapture(wnd);
        /* fall through */
    case WM_MOUSEMOVE:
    case WM_LBUTTONUP:
        if(!drag) break;
        dragX=(short)LOWORD(lp)-22;
        if(dragX<0) dragX=0;
        if(dragX>500) dragX=500;
        if(msg==WM_LBUTTONUP) {
            int resume=drag==2;
            drag=0;
            ReleaseCapture();
            seekTo((DWORD)((double)totalTicks*dragX/500.0));
            if(resume && owned) holdNotes(0);
            stamp=timeGetTime();
        } else {
            RECT area;
            SetRect(&area,12,12,532,84);
            InvalidateRect(wnd,&area,FALSE);
        }
        return 0;
    case WM_CANCELMODE:
        if(drag) {
            if(drag==2) holdNotes(0);
            drag=0;
            ReleaseCapture();
            stamp=timeGetTime();
            refresh();
        }
        break;
    case WM_COMMAND:
        if(wp==TRACKS) {
            if(HIWORD(lp)==LBN_DBLCLK) command(TRACKS);
        } else if(HIWORD(lp)==BN_CLICKED) command(wp);
        return 0;
    case WM_DRAWITEM: drawControl((LPDRAWITEMSTRUCT)lp);return TRUE;
    case WM_PAINT:
        dc=BeginPaint(wnd,&ps);
        panel(dc);
        EndPaint(wnd,&ps);
        return 0;
    case WM_DESTROY:
        silence();
        clearQueue();
        releaseSong();
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProc(wnd,msg,wp,lp);
}
static void startup(LPSTR cmd)
{
    char name[132];
    int n=0;
    while(*cmd==' ') cmd++;
    while(*cmd && n<126) {
        if(*cmd!='"') name[n++]=*cmd;
        cmd++;
    }
    while(n && name[n-1]==' ') n--;
    name[n]=0;
    if(!n) return;
    if(extension(name,".lst")) {
        if(readList(name)) commitQueue(0);
        else notice("无法读取播放列表。");
    } else {
        if(!extension(name,".rix")) lstrcat(name,".rix");
        if(stage("",name)) commitQueue(0);
        else notice("无效的乐曲路径。");
    }
    discardPending();
    refresh();
}
int PASCAL WinMain(HINSTANCE inst,HINSTANCE previous,LPSTR cmd,int show)
{
    WNDCLASS wc;
    RECT r;
    MSG msg;
    int n,periodOK;
    DWORD style=WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX|WS_CLIPCHILDREN;
    if(previous) {
        MessageBox(NULL,"已有播放器正在使用 OPL3 端口。","DERIX262",MB_OK);
        return 0;
    }
    appInst=inst;
    for(n=0;n<11;n++) channel_on[n]=1;
    face=CreateSolidBrush(PANEL);
    CLEAR(wc);
    wc.lpfnWndProc=PlayerProc;
    wc.hInstance=inst;
    wc.hIcon=LoadIcon(NULL,IDI_APPLICATION);
    wc.hCursor=LoadCursor(NULL,IDC_ARROW);
    wc.hbrBackground=face;
    wc.lpszClassName="Derix262Win";
    if(!RegisterClass(&wc)) {DeleteObject(face);return 0;}
    SetRect(&r,0,0,WIDE,TALL);
    AdjustWindowRect(&r,style,FALSE);
    mainWin=CreateWindow(wc.lpszClassName,"DERIX 中文版  |  RIX 音乐播放器",style,
        CW_USEDEFAULT,0,r.right-r.left,r.bottom-r.top,NULL,NULL,inst,NULL);
    if(mainWin && controls()) {
        ShowWindow(mainWin,show);
        UpdateWindow(mainWin);
        periodOK=(timeBeginPeriod(2)==0);
        startup(cmd);
        for(;;) {
            if(running()) {
                pump();
                if(!PeekMessage(&msg,NULL,0,0,PM_REMOVE)) {Yield();continue;}
                if(msg.message==WM_QUIT) break;
            } else if(!GetMessage(&msg,NULL,0,0)) break;
            if(msg.message==WM_KEYDOWN && shortcut(&msg)) continue;
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if(periodOK) timeEndPeriod(2);
    } else {
        if(mainWin) DestroyWindow(mainWin);
        MessageBox(NULL,"无法创建播放窗口。","DERIX262",MB_OK);
    }
    UnregisterClass(wc.lpszClassName,inst);
    DeleteObject(face);
    return 0;
}
