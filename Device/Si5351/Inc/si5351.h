#include "sys.h"
#include "iic.h"


#define SI5351_REF 26000000UL
#define SI5351_CLK0 0x00
#define SI5351_CLK1 0x01
#define SI5351_CLK2	0x02
#define SI5351_PLLA 0x00
#define SI5351_PLLB 0x01


#define SI5351_ADDR 0x60

#define SI5351_DRV_2 0b00
#define SI5351_DRV_4 0b01
#define SI5351_DRV_6 0b10
#define SI5351_DRV_8 0b11

#define SI5351_REG_DEVICE_STATUS 0
#define SI5351_REG_OUTPUT_CONTROL 3
#define SI5351_REG_PLL_SRC	15
#define SI5351_REG_CLK0_CTRL 16
#define SI5351_REG_CLK1_CTRL 17
#define SI5351_REG_CLK2_CTRL 18
#define SI5351_REG_CLK3_CTRL 19
#define SI5351_REG_CLK4_CTRL 20
#define SI5351_REG_CLK5_CTRL 21
#define SI5351_REG_CLK6_CTRL 22
#define SI5351_REG_CLK7_CTRL 23
#define SI5351_REG_CLK30_DIS 24
#define SI5351_REG_PLL_RST 177

#define SI5351_REG_PLL_RST_B 0b10000000
#define SI5351_REG_PLL_RST_A 0b00100000
#define SI5351_REG_PLL_RST_X (SI5351_REG_PLL_RST_B |SI5351_REG_PLL_RST_A)

#define SI5351_REGV_CLK_DOWN 0x80


#define SI5351_ERR_TNOACK 0x0
#define SI5351_ERR_PSTART 0x0
#define SI5351_ERR_PSEND  0x1
#define SI5351_OK 0xf0

#define _SI5351_GET_PLL_RST(__PLLx__) (__PLLx__ == SI5351_PLLA)? SI5351_REG_PLL_RST_A:\
									  (__PLLx__ == SI5351_PLLB)? SI5351_REG_PLL_RST_B:\
											  	  	  	  	 SI5351_REG_PLL_RST_X

typedef struct clk_link_structure {
	u8 clkx;
	u8 pllx;
	u8 drv;
	u32 freq;
	u8 msnx;
	u8 regs[16];
} ClkLink;


void Si5351_Init(void);
void Si5351_InitClk(ClkLink *link);
void Si5351_EnableClk(ClkLink link);
void Si5351_PowerDownClk(ClkLink *link);
void Si5351_PowerUpClk(ClkLink *link);
u8 Si5351_Test(void);
u8 Si5351_StartWrite(void);
u8 Si5351_WriteReg(u8 RegAddr, u8 byte);
u8 Si5351_ReadReg(u8 RegAddr);
void Si5351_AutoConfig(void);
void Si5351_SetFrequency(u32 f);
void Si5351_ConfigClkLink(ClkLink *link);
void Si5351_CalcRegisters(u32 fout, u8 *regs);

void Si5351_SetClkConfig(ClkLink * link);
void Si5351_ApplyClkConfig(ClkLink* link);

