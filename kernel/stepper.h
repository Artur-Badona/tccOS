#ifndef STEPPER_H
#define STEPPER_H

void init_stepper();
void step_toggle();
int  step_is_enabled();
void step_begin();
void step_end();
void step_pause();
void step_resume();
void step_sync_ui();

#endif
