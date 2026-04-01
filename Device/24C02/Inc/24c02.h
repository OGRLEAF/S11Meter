#include "sys.h"
#include "iic.h"

#define MT2402_ADDR		0b10100000

#define MT2402_OPT_W	(MT2402_ADDR)
#define MT2402_OPT_R	(MT2402_ADDR | 0b1)

void MT24C02_Init(void);
