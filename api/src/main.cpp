#include <iostream>
#include <DisplayManager.h>
#include <CubeProgrammer_API.h>
#include <Example1.h>
#include <Example2.h>
#include <Example3.h>
#include <Example_WB.h>
#include <I2C_Example.h>
#include <CAN_Example.h>
#include <SPI_Example.h>
#include <UART_Example.h>
#include <USB_Example.h>
#include <TSV_Flashing.h>
#include <MPU_SSP.h>
#include <HSM_Example.h>

extern unsigned int verbosityLevel;

int main()
{
    std::cout << "==== API Progamming Examples ===== " << std::endl ;

	int ret = 0;
    const char* loaderPath = "./.";
    displayCallBacks vsLogMsg;

    
	setLoadersPath(loaderPath);

	vsLogMsg.logMessage = DisplayMessage;
	vsLogMsg.initProgressBar = InitPBar;
	vsLogMsg.loadBar = lBar;
    setDisplayCallbacks(vsLogMsg);

    setVerbosityLevel(verbosityLevel = VERBOSITY_LEVEL_1);

    ret = Example1();
    //ret = Example2();
    //ret = Example3();
    //ret = Example_WB();
    //ret = I2C_Example();
    //ret = CAN_Example();
    //ret = SPI_Example();
    //ret = UART_Example();
    //ret = USB_Example();
    //ret = TSV_Flashing();
    //ret = MPU_SSP();
    //ret = HSM_Example();

    std::cout << "\n" << "Press enter to continue...";
	std::cin.get() ;
	return ret;
}