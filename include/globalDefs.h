#ifndef GLOBAL_DEFS_HPP
#define GLOBAL_DEFS_HPP

#include "Arduino.h"

struct timeStamps
{
    uint32_t tp1;
    uint32_t tp2;
    uint32_t tp3;
    uint32_t tp4;
    uint32_t tp5;
    uint32_t tp6;
    uint32_t tp7;
    uint32_t tp8;
    uint32_t tp9;
};

typedef enum 
{
    E_Undef,            // invalid state
    E_RunAccessPoint,   // run access point, show credentials on display
    E_InitialBoot,      // full sensor update, pull data via wifi, update display, initialize stuff??? -> is this operation mode needed?
    E_UpdateFull,       // full sensor update, pull data via wifi, update display
    E_UpdateReduced,    // full sensor update, update display
    E_UpdateDisplay,    // update display
} E_OperationMode_t;

#endif // GLOBAL_DEFS_HPP