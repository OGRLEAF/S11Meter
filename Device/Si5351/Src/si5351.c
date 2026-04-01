#include "si5351.h"
#include "stdio.h"
#include "register_config.h"

void Si5351_Init(void)
{
	Si5351_StartWrite();
	Si5351_WriteReg(SI5351_REG_OUTPUT_CONTROL, 0xff); // Disable all output
	for(int i=SI5351_REG_CLK0_CTRL;i<=SI5351_REG_CLK7_CTRL;i++){ // Power down all output
		Si5351_WriteReg(i, SI5351_REGV_CLK_DOWN);
	}
	Si5351_WriteReg(SI5351_REG_PLL_SRC, 0x00);	// Select XTAL
	Si5351_WriteReg(SI5351_REG_CLK30_DIS, 0b00010101);	// Set CLK3-0 disable state low
	Si5351_WriteReg(183, 0x12); // config load C
}

void Si5351_InitClk(ClkLink *link)
{
	u8 msx = link->clkx<<3;
	Si5351_WriteReg(msx + 42, 0x00);
	Si5351_WriteReg(msx + 43, 0x01);
	Si5351_WriteReg(msx + 47, 0x00);
	Si5351_WriteReg(msx + 48, 0x00);
	Si5351_WriteReg(msx + 49, 0x00);
}

void Si5351_EnableClk(ClkLink link)
{
	// Power up clkx
	u8 output_ctrl = Si5351_ReadReg(SI5351_REG_OUTPUT_CONTROL);
	output_ctrl = output_ctrl & (~(0x01<<link.clkx));
	u8 clkx_ctrl = (link.pllx<<5) | 0x40 | link.drv | 0b1100;
	Si5351_WriteReg(SI5351_REG_CLK0_CTRL + link.clkx, clkx_ctrl);
	Si5351_WriteReg(SI5351_REG_OUTPUT_CONTROL, output_ctrl);
}

void Si5351_PowerUpClk(ClkLink *link)
{
	u8 clkx_reg = SI5351_REG_CLK0_CTRL + link->clkx;
	u8 clkx_ctrl = Si5351_ReadReg(clkx_reg);
	clkx_ctrl = clkx_ctrl & 0b01111111;
	Si5351_WriteReg(clkx_reg, clkx_ctrl);
}

void Si5351_PowerDownClk(ClkLink *link)
{
	u8 clkx_reg = SI5351_REG_CLK0_CTRL + link->clkx;
	u8 clkx_ctrl = Si5351_ReadReg(clkx_reg);
	clkx_ctrl = clkx_ctrl | 0b10000000;
	Si5351_WriteReg(clkx_reg, clkx_ctrl);
}

u8 Si5351_Test(void)
{
	IIC_Start();
	u8 cmd = (SI5351_ADDR<<1) | 0x01;
	IIC_Send_Byte(cmd);
	u8 ret = IIC_Wait_Ack();
	return ret;
}

u8 Si5351_StartWrite(void)
{
	IIC_Start();
	IIC_Send_Byte((SI5351_ADDR<<1) | 0x00);
	return IIC_Wait_Ack();
}

u8 Si5351_StartRead(void)
{
	IIC_Start();
	IIC_Send_Byte((SI5351_ADDR<<1) | 0x01);
	return IIC_Wait_Ack();
}



u8 Si5351_Send(u8 byte)
{
	IIC_Send_Byte(byte);
	return IIC_Wait_Ack();
}

u8 Si5351_Read(void)
{
	return IIC_Read_Byte(0);
}


u8 Si5351_WriteReg(u8 RegAddr, u8 byte)
{
	u8 ret;
	ret = Si5351_StartWrite();
	if(ret==1) return SI5351_ERR_TNOACK<<4 | SI5351_ERR_PSTART;
	ret = Si5351_Send(RegAddr);
	if(ret==1) return SI5351_ERR_TNOACK<<4 | 0x02;
	ret = Si5351_Send(byte);
	if(ret==1) return SI5351_ERR_TNOACK<<4 | 0x03;
	IIC_Stop();
	return SI5351_OK;
}

u8 Si5351_WriteRegBurst(u8 startRegAddr, u8 *data, u8 size)
{
	Si5351_StartWrite();
	Si5351_Send(startRegAddr);
	for(u8 i=0;i<size;i++)
	{
		Si5351_Send(data[i]);
	}
	IIC_Stop();
	return SI5351_OK;
}

u8 Si5351_ReadReg(u8 RegAddr)
{
	u8 ret = 0x00;
	ret = Si5351_StartWrite();
	if(ret==1) return SI5351_ERR_TNOACK<<4 | 0x01;
	Si5351_Send(RegAddr);
	if(ret==1) return SI5351_ERR_TNOACK<<4 | 0x02;
	IIC_Stop();
	delay_us(10);
	IIC_Start();
	ret = Si5351_StartRead();
	if(ret==1) return SI5351_ERR_TNOACK<<4 | 0x03;
	ret = Si5351_Read();
	IIC_Stop();
	return ret;
}


void Si5351_AutoConfig(void)
{
	int i=0;
	for(i=0;i<SI5351A_REVB_REG_CONFIG_NUM_REGS;i++){
		si5351a_revb_register_t reg = si5351a_revb_registers[i];

		u16 addr = reg.address;
		u8 value = reg.value;
		Si5351_WriteReg(addr, value);
	}
}


/**
 * Set frequency
 */
void Si5351_SetFrequency(u32 freq)
{
	u8 regs[16];
	printf("Set up frequency: %ldHz\r\n", freq);
	Si5351_CalcRegisters(freq, regs);
	// LOAD PLLA Feedback Multisynth
	for(int i=0;i<8;i++)	// Confiure MSNP3~MSNP1
	{
		Si5351_WriteReg(26 +i , regs[i]);
	}
	for(int i=10;i<13;i++)	// Configure MSx_P1i
	{
		Si5351_WriteReg(34 +i , regs[i]);
	}

//	delay_ms(500);
	Si5351_WriteReg(177, 0x20); // PLLA RST
}

void Si5351_ConfigClkLink(ClkLink *link)
{
	Si5351_SetClkConfig(link);
	Si5351_ApplyClkConfig(link);
}

void Si5351_SetClkConfig(ClkLink * link)
{
	Si5351_CalcRegisters(link->freq, link->regs);
	// LOAD PLLA Feedback Multisynth
	link->msnx = link->pllx<<3;
}

void Si5351_ApplyClkConfig(ClkLink* link)
{
	u8 * regs = link->regs;
	u8 msnx = link->msnx;
	u8 msx = link->clkx<<3;
	//delay_us(650);
	Si5351_WriteRegBurst(44 + msx, regs + 10, 3);
	Si5351_WriteRegBurst(26 + msnx, regs  + 0, 8);
	Si5351_WriteReg(SI5351_REG_PLL_RST, _SI5351_GET_PLL_RST(link->pllx)); // PLLA RST
}

/**
 * Calculate registers by frequency value
 * Credit: https://www.rfzero.net/tutorials/si5351a/
 */
void Si5351_CalcRegisters(u32 fout, u8 *regs)
{
    uint32_t fref = SI5351_REF;                  // The reference frequency

    // Calc Output Multisynth Divider and R with e = 0 and f = 1 => msx_p2 = 0 and msx_p3 = 1
    uint32_t d = 4;
    uint32_t msx_p1 = 0;                         // If fout > 150 MHz then MSx_P1 = 0 and MSx_DIVBY4 = 0xC0, see datasheet 4.1.3
    int msx_divby4 = 0;
    int rx_div = 0;
    int r = 1;

    if (fout > 150000000UL)
        msx_divby4 = 0x0C;                       // MSx_DIVBY4[1:0] = 0b11, see datasheet 4.1.3
    else if (fout < 292969UL)                    // If fout < 500 kHz then use R divider, see datasheet 4.2.2. In reality this means > 292 968,75 Hz when d = 2048
    {
        int rd = 0;
        while ((r < 128) && (r * fout < 292969UL))
        {
            r <<= 1;
            rd++;
        }
        rx_div = rd << 4;

        d = 600000000UL / (r * fout);            // Use lowest VCO frequency but handle d minimum
        if (d % 2)                               // Make d even to reduce spurious and phase noise/jitter, see datasheet 4.1.2.1.
            d++;

        if (d * r * fout < 600000000UL)          // VCO frequency to low check and maintain an even d value
            d += 2;
    }
    else                                         // 292968 Hz <= fout <= 150 MHz
    {
        d = 600000000UL / fout;                  // Use lowest VCO frequency but handle d minimum
        if (d < 6)
            d = 6;
        else if (d % 2)                          // Make d even to reduce phase noise/jitter, see datasheet 4.1.2.1.
           d++;

        if (d * fout < 600000000UL)              // VCO frequency to low check and maintain an even d value
            d += 2;
    }
    msx_p1 = 128 * d - 512;

    uint32_t fvco = (uint32_t) d * r * fout;

    // Calc Feedback Multisynth Divider
    double fmd = (double)fvco / fref;            // The FMD value has been found
    int a = fmd;                                 // a is the integer part of the FMD value

    double b_c = (double)fmd - a;                // Get b/c
    uint32_t c = 1048575UL;
    uint32_t b = (double)b_c * c;
    if (b > 0)
    {
        c = (double)b / b_c + 0.5;               // Improves frequency precision in some cases
        if (c > 1048575UL)
            c = 1048575UL;
    }

    uint32_t msnx_p1 = 128 * a + 128 * b / c - 512;   // See datasheet 3.2
    uint32_t msnx_p2 = 128 * b - c * (128 * b / c);
    uint32_t msnx_p3 = c;

    // Feedback Multisynth Divider registers
    regs[0] = (msnx_p3 >> 8) & 0xFF;
    regs[1] = msnx_p3 & 0xFF;
    regs[2] = (msnx_p1 >> 16) & 0x03;
    regs[3] = (msnx_p1 >> 8) & 0xFF;
    regs[4] = msnx_p1 & 0xFF;
    regs[5] = ((msnx_p3 >> 12) & 0xF0) + ((msnx_p2 >> 16) & 0x0F);
    regs[6] = (msnx_p2 >> 8) & 0xFF;
    regs[7] = msnx_p2 & 0xFF;

    // Output Multisynth Divider registers
    regs[8] = 0;                                  // (msx_p3 >> 8) & 0xFF
    regs[9] = 1;                                  // msx_p3 & 0xFF
    regs[10] = rx_div + msx_divby4 + ((msx_p1 >> 16) & 0x03);
    regs[11] = (msx_p1 >> 8) & 0xFF;
    regs[12] = msx_p1 & 0xFF;
    regs[13] = 0;                                 // ((msx_p3 >> 12) & 0xF0) + (msx_p2 >> 16) & 0x0F
    regs[14] = 0;                                 // (msx_p2 >> 8) & 0xFF
    regs[15] = 0;                                 // msx_p2 & 0xFF

}
