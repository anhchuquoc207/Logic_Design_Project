#include <Arduino.h>
#include "projects.h" 

// ==========================================
//      PROJECT SELECTOR (Uncomment ONE)
// ==========================================

 #define RUN_CREDIT_1
// #define RUN_CREDIT_2
// #define RUN_CREDIT_4
// #define RUN_TASK_1
// #define RUN_TASK_2
// #define RUN_TASK_3_4
// #define RUN_TASK_5

// ==========================================

void setup() {
    #ifdef RUN_CREDIT_1
        setup_credit_1();
    #elif defined(RUN_CREDIT_2)
        setup_credit_2();
    #elif defined(RUN_CREDIT_4)
        setup_credit_4();
    #elif defined(RUN_TASK_1)
        setup_task_1();
    #elif defined(RUN_TASK_2)
        setup_task_2();
    #elif defined(RUN_TASK_3_4)
        setup_task_3_4();
    #elif defined(RUN_TASK_5)
        setup_task_5();
    #endif
}

void loop() {
    #ifdef RUN_CREDIT_1
        loop_credit_1();
    #elif defined(RUN_CREDIT_2)
        loop_credit_2();
    #elif defined(RUN_CREDIT_4)
        loop_credit_4();
    #elif defined(RUN_TASK_1)
        loop_task_1();
    #elif defined(RUN_TASK_2)
        loop_task_2();
    #elif defined(RUN_TASK_3_4)
        loop_task_3_4();
    #elif defined(RUN_TASK_5)
        loop_task_5();
    #endif
}