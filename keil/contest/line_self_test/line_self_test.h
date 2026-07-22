#ifndef LINE_SELF_TEST_H
#define LINE_SELF_TEST_H

#include <stdint.h>

typedef enum {
    LINE_TEST_STOPPED = 0,
    LINE_TEST_NORMAL,
    LINE_TEST_LEFT_CORNER,
    LINE_TEST_RIGHT_CORNER,
    LINE_TEST_CROSS,
    LINE_TEST_SEARCH_LEFT,
    LINE_TEST_SEARCH_RIGHT,
    LINE_TEST_FAULT_STOP
} LineSelfTestState;

typedef enum {
    LINE_TEST_FAULT_NONE = 0,
    LINE_TEST_FAULT_LINE_LOST = 1,
    LINE_TEST_FAULT_LEFT_ENCODER = 2,
    LINE_TEST_FAULT_RIGHT_ENCODER = 3
} LineSelfTestFault;

void LineSelfTest_Init(void);
void LineSelfTest_Start(void);
void LineSelfTest_Stop(void);
void LineSelfTest_Tick10ms(void);
uint8_t LineSelfTest_IsRunning(void);
LineSelfTestState LineSelfTest_GetState(void);
LineSelfTestFault LineSelfTest_GetFault(void);

#endif
