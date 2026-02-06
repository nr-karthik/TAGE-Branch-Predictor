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
const char *studentName = "Karthik Nandagudi Raviprakash";
const char *studentID = "A69041791";
const char *email = "knandagudiraviprakas@ucsd.edu";

//------------------------------------//
//      Predictor Configuration       //
//------------------------------------//

// Handy Global for use in output routines
const char *bpName[4] = {"Static", "Gshare",
                         "Tournament", "Custom"};

// define number of bits required for indexing the BHT here.
int globalHistoryBits = 13; // Number of bits used for Global History
int bpType;            // Branch Prediction Type
int verbose; 
int localHistoryBits = 10;
int pcIndexBits = 10;

//------------------------------------//
//      Predictor Data Structures     //
//------------------------------------//

uint32_t global_history;
uint32_t global_mask;
uint32_t local_mask;
uint32_t pc_mask;

//
// TODO: Add your own Branch Predictor data structures here
//
// gshare
uint8_t *bht_gshare;
uint64_t ghistory;

uint16_t *local_BHT;
uint8_t *local_PHT;
uint8_t *global_PHT;
uint8_t *choice_PHT;

//------------------------------------//
//        Predictor Functions         //
//------------------------------------//

// Initialize the predictor
//

// predictor functions
void init_gshare()
{
  int bht_entries = 1 << globalHistoryBits;
  bht_gshare = (uint8_t *)malloc(bht_entries * sizeof(uint8_t));
  int i = 0;
  for (i = 0; i < bht_entries; i++)
  {
    bht_gshare[i] = WN;
  }
  ghistory = 0;
}

uint8_t gshare_predict(uint32_t pc)
{
  // get lower ghistoryBits of pc
  uint32_t bht_entries = 1 << globalHistoryBits;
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

void train_gshare(uint32_t pc, uint8_t outcome)
{
  // get lower ghistoryBits of pc
  uint32_t bht_entries = 1 << globalHistoryBits;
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

void cleanup_gshare()
{
  free(bht_gshare);
}

uint32_t make_mask(uint32_t size)
{
  uint32_t mmask = 0;
  for(int i=0;i<size;i++)
  {
    mmask = mmask | 1<<i;
  }
  return mmask;
}

void init_predictor()
{

  global_history = 0;
  global_mask = make_mask(globalHistoryBits);
  local_mask = make_mask(localHistoryBits);
  pc_mask = make_mask(pcIndexBits);


  switch (bpType)
  {
  case STATIC:
    {
      break;
    }
  case GSHARE:
    {// Initialize GSHARE predictor
      init_gshare();
    break;
  }
  case TOURNAMENT:
      {
        int size = 1 << pcIndexBits;
        local_BHT = (uint16_t *)malloc(size * sizeof(uint16_t));
        for(int i = 0; i<size; i++){
          local_BHT[i] = WN;
        }

        size = 1 << localHistoryBits;
        local_PHT = (uint8_t *)malloc(size * sizeof(uint8_t));
        for(int i = 0; i<size; i++){
          local_PHT[i] = 3; 
        }

        size = 1 << globalHistoryBits;
        global_PHT = (uint8_t *) malloc(size * sizeof(uint8_t));
        for(int i = 0; i<size; i++){
          global_PHT[i] = WN;
        }

        choice_PHT = (uint8_t *)malloc(size * sizeof(uint8_t));
        for(int i = 0; i<size; i++){
          choice_PHT[i] = WN;
        }
    break;
      }
  case CUSTOM:
    {
      break;
    }
  default:{
    break;
  }
  }
  }


// Make a prediction for conditional branch instruction at PC 'pc'
// Returning TAKEN indicates a prediction of taken; returning NOTTAKEN
// indicates a prediction of not taken
//
uint32_t make_prediction(uint32_t pc, uint32_t target, uint32_t direct)
{

  uint32_t prediction;

  // Make a prediction based on the bpType
  switch (bpType)
  {
  case STATIC:
    {return TAKEN;
    }
  case GSHARE:{
    return gshare_predict(pc);
  }
  case TOURNAMENT:
    
    {
      uint32_t global_index = global_history & global_mask;
      uint8_t chooser = choice_PHT[global_index];

      if(chooser <= WN){
        uint32_t pc_index = pc & pc_mask;
        uint32_t local_history = local_BHT[pc_index] & local_mask;
        uint8_t local_counter = local_PHT[local_history];
        prediction = local_counter >= 4 ? TAKEN : NOTTAKEN;
      }else{
        prediction = global_PHT[global_index];
      }

      if(prediction == WT || prediction == ST){
        return TAKEN;
      }else{
        return NOTTAKEN;
      }
    }
  case CUSTOM:{
    return NOTTAKEN;
  }
  default:{
    break;
  }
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
    case STATIC:{
      return;
    }
    case GSHARE:{
      return train_gshare(pc, outcome);
    }
    case TOURNAMENT:
      {
        uint32_t global_index = global_history & global_mask;
        uint8_t chooser = choice_PHT[global_index];
        uint32_t pc_index = pc & pc_mask;
        uint32_t local_history = local_BHT[pc_index] & local_mask;

        int local_prediction = local_PHT[local_history];
        int global_prediction = global_PHT[global_index];

        // if(global_prediction == outcome && local_prediction != outcome && chooser != ST){
        //   choice_PHT[global_index]++;
        // }else if(global_prediction != outcome && local_prediction == outcome && chooser != ST){
        //   choice_PHT[global_index]--;
        // }

        if (global_prediction == outcome && local_prediction != outcome) {
          if (choice_PHT[global_index] < 3) choice_PHT[global_index]++;
        } else if (global_prediction != outcome && local_prediction == outcome) {
          if (choice_PHT[global_index] > 0) choice_PHT[global_index]--;
        }


        if(outcome == TAKEN){
          if(local_PHT[local_history] < ST){
            local_PHT[local_history]++;
          }
          if(global_PHT[global_index] < ST){
            global_PHT[global_index]++;
          }
        }else{
          if(local_PHT[local_history] > SN){
            local_PHT[local_history]--;
          }
          if(global_PHT[global_index] > SN){
            global_PHT[global_index]--;
          }
        }

        local_BHT[pc_index] = ((local_BHT[pc_index] << 1) | outcome) & local_mask;
        global_history = ((global_history << 1) | outcome) & global_mask;
      return; 
      }
    case CUSTOM:{
      return;
    }
    default:{
      break;
    }
    }
  }
}
