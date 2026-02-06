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
int localHistoryBits = 9;
int pcIndexBits = 11;


//------------------------------------//
//      Predictor Data Structures     //
//------------------------------------//

uint32_t global_history;
uint32_t global_bit_count;
uint32_t local_bit_count;
uint32_t pc_bit_count;

//
// TODO: Add your own Branch Predictor data structures here
//
// gshare
uint8_t *bht_gshare;
uint64_t ghistory;

// for tournament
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

uint32_t getIndexBitCount(uint32_t size)
{
  uint32_t totalcount = 0;
  for(int i=0;i<size;i++)
  {
    totalcount = totalcount | 1<<i;
  }
  return totalcount;
}

void initTournament(){

  global_history = 0;
  global_bit_count = getIndexBitCount(globalHistoryBits);
  local_bit_count = getIndexBitCount(localHistoryBits);
  pc_bit_count = getIndexBitCount(pcIndexBits);

  int size = 1 << pcIndexBits;
  local_BHT = (uint16_t *)malloc(size * sizeof(uint16_t));
  for(int i = 0; i<size; i++){
    local_BHT[i] = 0;
  }

  size = 1 << localHistoryBits;
  local_PHT = (uint8_t *)malloc(size * sizeof(uint8_t));
  for(int i = 0; i<size; i++){
    local_PHT[i] = 4; 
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
}

uint32_t tournamentPredict(uint32_t pc){

  uint32_t prediction;
  {
      uint32_t global_index = global_history & global_bit_count;
      uint8_t chooser = choice_PHT[global_index];
      uint32_t pc_index = pc & pc_bit_count;
      uint32_t local_history = local_BHT[pc_index] & local_bit_count;
      uint8_t local_counter = local_PHT[local_history];
      uint8_t global_counter = global_PHT[global_index];

      if(chooser <= WN){
        prediction = local_counter >= 4 ? TAKEN : NOTTAKEN;
      }else{
        prediction = (global_counter >= 2) ? TAKEN : NOTTAKEN;
      }

      return prediction;
    }
}

void trainTournament(uint32_t pc, uint8_t outcome){
    uint32_t global_index = global_history & global_bit_count;
    uint8_t chooser = choice_PHT[global_index];
    uint32_t pc_index = pc & pc_bit_count;
    uint32_t local_history = local_BHT[pc_index] & local_bit_count;

    // if(global_prediction == outcome && local_prediction != outcome && chooser != ST){
    //   choice_PHT[global_index]++;
    // }else if(global_prediction != outcome && local_prediction == outcome && chooser != ST){
    //   choice_PHT[global_index]--;
    // }

    int local_prediction = (local_PHT[local_history] >= 4) ? TAKEN : NOTTAKEN;
    int global_prediction = (global_PHT[global_index] >= 2) ? TAKEN : NOTTAKEN;

    if (global_prediction == outcome && local_prediction != outcome) {
      if (choice_PHT[global_index] < 3) choice_PHT[global_index]++;
    } else if (global_prediction != outcome && local_prediction == outcome) {
      if (choice_PHT[global_index] > 0) choice_PHT[global_index]--;
    }

    // if (outcome == TAKEN && local_PHT[local_history] < 7) local_PHT[local_history]++;
    // else if (outcome == NOTTAKEN && local_PHT[local_history] > 0) local_PHT[local_history]--;

    if(outcome == TAKEN){
      if(local_PHT[local_history] < 7) local_PHT[local_history]++;
    } else {
      if(local_PHT[local_history] > 0) local_PHT[local_history]--;
    }

    if(outcome == TAKEN){
      if(global_PHT[global_index] < ST){
        global_PHT[global_index]++;
      }
    }else{
      if(global_PHT[global_index] > SN){
        global_PHT[global_index]--;
      }
    }

    local_BHT[pc_index] = ((local_BHT[pc_index] << 1) | outcome) & local_bit_count;
    global_history = ((global_history << 1) | outcome) & global_bit_count;
}


#define totalTageTables 5
#define totalhistory_bits 64
int tage_tablesSizes[totalTageTables];

typedef struct {
  int8_t counterBit : 3;     
  uint16_t tag : 12;   
  uint8_t usefulnessBit : 2;
} tageTable_entry;

uint8_t *bimodalTable;
tageTable_entry *tageTable[totalTageTables];
int tage_historyyLenghtgths[totalTageTables] = {4, 8, 16, 32, 48};
uint64_t TAGE_GH = 0;

static inline uint32_t tage_index(uint32_t pc, int historyyLenght, int tablesSize) {
  uint64_t history = TAGE_GH & ((1ULL << historyyLenght) - 1);
  uint32_t mix = (pc ^ (pc >> 2) ^ (history) ^ (history >> (historyyLenght / 2)));
  return (mix * 0x9e3779b1u) & (tablesSize - 1);

}

static inline uint16_t tage_tag(uint32_t pc, int historyLength) {
  uint64_t history = TAGE_GH & ((1ULL << historyLength) - 1);
  return (uint16_t)((pc ^ (history >> 2)) & 0xFFF);
}

void initTage(){
    #define bimodalTableSize 2048
    bimodalTable = (uint8_t *)malloc(bimodalTableSize * sizeof(uint8_t));
    for (int i = 0; i < bimodalTableSize; i++)
        bimodalTable[i] = 2;

    int fixed_sizes[totalTageTables] = {1792, 1024, 512, 256, 128};

    for (int t = 0; t < totalTageTables; t++)
    {
        tage_tablesSizes[t] = fixed_sizes[t]; 

        tageTable[t] = (tageTable_entry *)malloc(tage_tablesSizes[t] * sizeof(tageTable_entry));
        for (int i = 0; i < tage_tablesSizes[t]; i++)
        {
            tageTable[t][i].counterBit = 0;
            tageTable[t][i].tag = 0;
            tageTable[t][i].usefulnessBit = 0;
        }
    }
    TAGE_GH = 0;
}


uint8_t tagePredict(uint32_t pc) {
    int provider = -1;
    int providerIndex = 0;
    int8_t providerCounter = 0;

    int alternate = -1;
    int alternateIndex = 0;
    int8_t alternateCountr = 0;

    for (int i = totalTageTables - 1; i >= 0; i--) {
        uint32_t index = tage_index(pc, tage_historyyLenghtgths[i], tage_tablesSizes[i]);
        uint16_t tag = tage_tag(pc, tage_historyyLenghtgths[i]);
        if (tageTable[i][index].tag == tag) {
            if (provider == -1) {
                provider = i;
                providerIndex = index;
                providerCounter = tageTable[i][index].counterBit;
            } else if (alternate == -1) {
                alternate = i;
                alternateIndex = index;
                alternateCountr = tageTable[i][index].counterBit;
            }
        }
    }

    int baseindex = pc % bimodalTableSize;
    uint8_t basepredictor = (bimodalTable[baseindex] >= 2) ? TAKEN : NOTTAKEN;

    if (provider >= 0) {
        uint8_t providerUseful = tageTable[provider][providerIndex].usefulnessBit;
        if ((providerCounter >= -1 && providerCounter <= 1) && providerUseful < 2) {
            if (alternate >= 0) {
                return (alternateCountr >= 0) ? TAKEN : NOTTAKEN;
            } else {
                return basepredictor;
            }
        }
        return (providerCounter >= 0) ? TAKEN : NOTTAKEN;
    }

    return basepredictor;
}


void trainTage(uint32_t pc, uint8_t outcome) {
    int baseindex = pc % bimodalTableSize;

    if (outcome == TAKEN && bimodalTable[baseindex] < 3)
        bimodalTable[baseindex]++;
    else if (outcome == NOTTAKEN && bimodalTable[baseindex] > 0)
        bimodalTable[baseindex]--;

    int provider = -1, providerIndex = 0;
    int alternate = -1, alternateIndex = 0;

    for (int t = totalTageTables - 1; t >= 0; t--) {
        uint32_t index = tage_index(pc, tage_historyyLenghtgths[t], tage_tablesSizes[t]);
        uint16_t tag = tage_tag(pc, tage_historyyLenghtgths[t]);

        if (tageTable[t][index].tag == tag) {
            if (provider == -1) {
                provider = t;
                providerIndex = index;
            } else if (alternate == -1) {
                alternate = t;
                alternateIndex = index;
            }
        }
    }

    int8_t providerCounter = 0;
    int8_t alternateCountr = 0;
    if (provider >= 0) providerCounter = tageTable[provider][providerIndex].counterBit;
    if (alternate >= 0) alternateCountr = tageTable[alternate][alternateIndex].counterBit;

    if (provider >= 0) {
        if (outcome == TAKEN && providerCounter < 3)
            tageTable[provider][providerIndex].counterBit++;
        else if (outcome == NOTTAKEN && providerCounter > -4)
            tageTable[provider][providerIndex].counterBit--;
        uint8_t providerUseful = tageTable[provider][providerIndex].usefulnessBit;
        int8_t provider_pred = (providerCounter >= 0) ? TAKEN : NOTTAKEN;
        int8_t alternatPrediction = (alternate >= 0) ? ((alternateCountr >= 0) ? TAKEN : NOTTAKEN)
                                           : ((bimodalTable[baseindex] >= 2) ? TAKEN : NOTTAKEN);
        if (provider_pred == outcome && alternatPrediction != outcome) {
            if (providerUseful < 3) tageTable[provider][providerIndex].usefulnessBit++;
        } else if (provider_pred != outcome && alternatPrediction == outcome) {
            if (providerUseful > 0) tageTable[provider][providerIndex].usefulnessBit--;
        }
    }
    else {
        for (int t = totalTageTables - 1; t >= 0; t--) {
            uint32_t index = tage_index(pc, tage_historyyLenghtgths[t], tage_tablesSizes[t]);
            if (tageTable[t][index].usefulnessBit == 0) {
                tageTable[t][index].tag = tage_tag(pc, tage_historyyLenghtgths[t]);
                tageTable[t][index].counterBit = (outcome == TAKEN) ? 0 : -1; // weak
                tageTable[t][index].usefulnessBit = 0;
                break;
            }
        }
    }

    uint64_t mask = (totalhistory_bits >= 64) ? UINT64_MAX : ((1ULL << totalhistory_bits) - 1);
    TAGE_GH = ((TAGE_GH << 1) | outcome) & mask;
}


void init_predictor(){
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
    
    case CUSTOM:
      {
        initTage();
        break;
      }
      case TOURNAMENT:
        {
          initTournament();
          break;
        }
    default:
      {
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
      return tournamentPredict(pc);
    }
  case CUSTOM:{

    return tagePredict(pc);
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
      return trainTournament(pc, outcome); 
      }
    case CUSTOM:{
      return trainTage(pc, outcome);
    }
    default:{
      break;
    }
    }
  }
}
