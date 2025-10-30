//========================================================//
//  predictor.c                                           //
//  Source file for the Branch Predictor                  //
//                                                        //
//  Implement the various branch predictors below as      //
//  described in the README                               //
//========================================================//
#include <stdio.h>
#include <math.h>
#include "predictor.h"

//
// TODO:Student Information
//
const char *studentName = "Zitong Wang";
const char *studentID = "A69041899";
const char *email = "ziw161@ucsd.edu";

//------------------------------------//
//      Predictor Configuration       //
//------------------------------------//

// Handy Global for use in output routines
const char *bpName[4] = {"Static", "Gshare",
                         "Tournament", "Custom"};

// define number of bits required for indexing the BHT here.
int ghistoryBits = 15; // Number of bits used for Global History
int bpType;            // Branch Prediction Type
int verbose;

//tornament predictor
int torna_local_hist = 10;
int torna_global_hist = 13;

//------------------------------------//
//      Predictor Data Structures     //
//------------------------------------//

//
// TODO: Add your own Branch Predictor data structures here
//
// gshare
uint8_t *bht_gshare;   // 8-bit unsigned
uint64_t ghistory;

//tornament
uint32_t *torna_local_pht;
uint32_t *torna_local_bht;
uint32_t *torna_global_bht;
uint32_t *torna_chooser;
uint32_t torna_global_history;
// uint64_t torna_local_history;



//------------------------------------//
//        Predictor Functions         //
//------------------------------------//

// Initialize the predictor
//

// gshare functions
void init_gshare()
{
  int bht_entries = 1 << ghistoryBits;     
  //BHT SIZE = entries*2-bit :2^15*2 = 32K*2bit=64Kbits
  bht_gshare = (uint8_t *)malloc(bht_entries * sizeof(uint8_t));
  int i = 0;
  for (i = 0; i < bht_entries; i++)
  {
    bht_gshare[i] = WN;   //Weakly not-taken 01
  }
  ghistory = 0;
}

void init_tournament()
{
  int local_bht_entries = 1 << torna_local_hist;
  int global_bht_entries = 1 << torna_global_hist;
  torna_local_pht = (uint32_t *)malloc(local_bht_entries * sizeof(uint32_t));
  torna_local_bht = (uint32_t *)malloc(local_bht_entries * sizeof(uint32_t));
  torna_global_bht = (uint32_t *)malloc(global_bht_entries * sizeof(uint32_t));
  torna_chooser = (uint32_t *)malloc(global_bht_entries * sizeof(uint32_t));
  int m = 0;
  int n = 0;
  for(m = 0; m < local_bht_entries; m++)
  {
    torna_local_bht[m] = T4;
    torna_local_pht[m] = 0;
  }
  for(n = 0; n < global_bht_entries; n++)
  {
    torna_global_bht[n] = WT;
    torna_chooser[n]    = WL;    
  }                          
  torna_global_history = 0; 
} 

uint8_t gshare_predict(uint32_t pc)
{
  // get lower ghistoryBits of pc
  uint32_t bht_entries = 1 << ghistoryBits;
  uint32_t pc_lower_bits = pc & (bht_entries - 1);
  uint32_t ghistory_lower_bits = ghistory & (bht_entries - 1);
  uint32_t index = pc_lower_bits ^ ghistory_lower_bits;
  switch (bht_gshare[index])
  {
  case WN:
    return NOTTAKEN;
  case SN:
    return NOTTAKEN;
  case WT:
    return TAKEN;
  case ST:
    return TAKEN;
  default:
    printf("Warning: Undefined state of entry in GSHARE BHT!\n");
    return NOTTAKEN;
  }
}

uint8_t torna_predict(uint32_t pc)
{
  uint32_t local_bht_entries = 1 << torna_local_hist;
  uint32_t global_bht_entries = 1 << torna_global_hist;
  uint32_t pc_lower_bits = pc & (local_bht_entries - 1);
  uint32_t local_bht_index = torna_local_pht[pc_lower_bits];
  uint8_t  local_pred_out;
  uint32_t torna_global_index = torna_global_history & (global_bht_entries - 1);
  uint8_t  global_pred_out;
  switch(torna_local_bht[local_bht_index])
  {
  case NT0:
    local_pred_out = NOTTAKEN;
    break;
  case NT1:
    local_pred_out = NOTTAKEN;       
    break;
  case NT2:
    local_pred_out = NOTTAKEN;
    break;
  case NT3:
    local_pred_out = TAKEN;   
    break;
  case T4:
    local_pred_out = TAKEN;
    break;
  case T5:
    local_pred_out = TAKEN;
    break;
  case T6:
    local_pred_out = TAKEN;
    break;
  case T7:
    local_pred_out = TAKEN;
    break; 
  }
  switch(torna_global_bht[torna_global_index])
  {
  case WN:
    global_pred_out = NOTTAKEN;
    break;
  case SN:
    global_pred_out = NOTTAKEN;
    break;
  case WT:
    global_pred_out = TAKEN;
    break;
  case ST:
    global_pred_out = TAKEN;
    break;
  }
  switch(torna_chooser[torna_global_index])
  {
  case WL:
    return local_pred_out;
  case SL:
    return local_pred_out;
  case WG:
    return global_pred_out;
  case SG:
    return global_pred_out;
  }

} 
void train_gshare(uint32_t pc, uint8_t outcome)
{
  // get lower ghistoryBits of pc
  uint32_t bht_entries = 1 << ghistoryBits;
  uint32_t pc_lower_bits = pc & (bht_entries - 1);
  uint32_t ghistory_lower_bits = ghistory & (bht_entries - 1);
  uint32_t index = pc_lower_bits ^ ghistory_lower_bits;

  // Update state of entry in bht based on outcome
  switch (bht_gshare[index])
  {
  case WN:
    bht_gshare[index] = (outcome == TAKEN) ? WT : SN;
    break;
  case SN:
    bht_gshare[index] = (outcome == TAKEN) ? WN : SN;
    break;
  case WT:
    bht_gshare[index] = (outcome == TAKEN) ? ST : WN;
    break;
  case ST:
    bht_gshare[index] = (outcome == TAKEN) ? ST : WT;
    break;
  default:
    printf("Warning: Undefined state of entry in GSHARE BHT!\n");
    break;
  }

  // Update history register
  ghistory = ((ghistory << 1) | outcome);
}

void train_torna(uint32_t pc, uint8_t outcome)
{
   uint32_t local_bht_entries = 1 << torna_local_hist;
   uint32_t global_bht_entries = 1 << torna_global_hist;
   uint32_t pc_lower_bits = pc & (local_bht_entries - 1);
   uint32_t local_bht_index = torna_local_pht[pc_lower_bits];
   uint8_t  local_pred_out = torna_local_bht[local_bht_index];
   uint32_t torna_global_index = torna_global_history & (global_bht_entries - 1);
   uint8_t  global_pred_out = torna_global_bht[torna_global_index];
   switch(torna_local_bht[local_bht_index])
   {
   case NT0:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? NT1 : NT0;
     break;
   case NT1:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? NT2 : NT0;
     break;
   case NT2:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? NT3 : NT1;
     break;
   case NT3:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? T4 : NT2;
     break;
   case T4:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? T5 : NT3;
     break;
   case T5:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? T6 : T4;
     break;
   case T6:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? T7 : T5;
     break;
   case T7:
     torna_local_bht[local_bht_index] = (outcome == TAKEN) ? T7 : T6;
     break;
   default:
     printf("Warning: Undefined state of entry in TOURNAMENT LOCAL BHT!\n");
     break;
   }
   switch(torna_global_bht[torna_global_index])
   {
   case WN:
     torna_global_bht[torna_global_index] = (outcome == TAKEN) ? WT : SN;
     break;
   case SN:
     torna_global_bht[torna_global_index] = (outcome == TAKEN) ? WT : SN;   
     break;   
   case WT:
     torna_global_bht[torna_global_index] = (outcome == TAKEN) ? WT : SN;   
     break;
   case ST:
     torna_global_bht[torna_global_index] = (outcome == TAKEN) ? WT : SN;   
     break;
   default:                                                                    
     printf("Warning: Undefined state of entry in TOURNAMENT GLOBAL BHT!\n");   
     break;
   }
  // if(local_pred_out != global_pred_out)
  // {
   switch(torna_chooser[torna_global_index])
   {
   case WL:
     torna_chooser[torna_global_index] = (outcome == local_pred_out) ? SL : WG;
     break;
   case SL:
     torna_chooser[torna_global_index] = (outcome == local_pred_out) ? SL : WL;
     break;
   case WG:
     torna_chooser[torna_global_index] = (outcome == global_pred_out) ? SG : WL;
     break;
   case SG:
     torna_chooser[torna_global_index] = (outcome == global_pred_out) ? SG : WG;
     break;
   defalut:
     printf("Warning: Undefined state of entry in TOURNAMENT GLOBAL CHOOSER!\n");
     break;
   }
  // }
   torna_global_history = ((torna_global_history << 1) | outcome);
   torna_local_pht[pc_lower_bits] = ( (torna_local_pht[pc_lower_bits] << 1) | outcome ) & (local_bht_entries - 1);
}
   
void init_predictor()
{
  switch (bpType)
  {
  case STATIC:
    break;
  case GSHARE:
    init_gshare();
    break;
  case TOURNAMENT:
    init_tournament();
    break;
  case CUSTOM:
    break;
  default:
    break;
  }
}

// Make a prediction for conditional branch instruction at PC 'pc'
// Returning TAKEN indicates a prediction of taken; returning NOTTAKEN
// indicates a prediction of not taken
//
uint32_t make_prediction(uint32_t pc, uint32_t target, uint32_t direct)
{

  // Make a prediction based on the bpType
  switch (bpType)
  {
  case STATIC:
    return TAKEN;
  case GSHARE:
    return gshare_predict(pc);
  case TOURNAMENT:
    return torna_predict(pc);
  case CUSTOM:
    return NOTTAKEN;
  default:
    break;
  }

  // If there is not a compatable bpType then return NOTTAKEN
  return NOTTAKEN;
}

// Train the predictor the last executed branch at PC 'pc' and with
// outcome 'outcome' (true indicates that the branch was taken, false
// indicates that the branch was not taken)
//

void train_predictor(uint32_t pc, uint32_t target, uint32_t outcome, uint32_t condition, uint32_t call, uint32_t ret, uint32_t direct)
{
  if (condition)
  {
    switch (bpType)
    {
    case STATIC:
      return;
    case GSHARE:
      return train_gshare(pc, outcome);
    case TOURNAMENT:
      return train_torna(pc, outcome);
    case CUSTOM:
      return;
    default:
      break;
    }
  }
}
