
#include "CLidar_Operations.hpp"
#include "lidarMathFunc.hpp"
#include "CMolecularData.hpp"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <strings.h>
#include <vector>
#include <algorithm>
#include <functional>

CLidar_Operations::CLidar_Operations(strcGlobalParameters *glbParam) 
{
  dummy   = (double *)new double[glbParam->nBins];
  pr_misc = (double *)new double[glbParam->nBins];
  pr2_i   = (double *)new double[glbParam->nBins];
  prS     = (double *)new double[glbParam->nBins];

  errRMS_Bias = (double *)new double[nBiasRes_Auto];
  b_i = (double *)new double[nBiasRes_Auto + 1];
  coeff = (double *)new double[2];

  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "deltaNorm", "int", (int *)&deltaNorm); 
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "avg_Points_Cloud_Mask", "int", (int *)&avg_Points_Cloud_Mask);
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "std_factor_layer_mask", "double", (double *)&std_factor_layer_mask);
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "stepScanCloud", "int", (int *)&stepScanCloud);
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "DELTA_RANGE_LIM_BINS", "int", (int *)&DELTA_RANGE_LIM_BINS);
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "CLOUD_MIN_THICK", "int", (int *)&CLOUD_MIN_THICK);

  char compute_pbl_mask_buf[128] = {0};
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "COMPUTE_PBL_MASK", "string", compute_pbl_mask_buf, sizeof(compute_pbl_mask_buf));
  compute_pbl_mask.assign(compute_pbl_mask_buf);
  char compute_layer_mask_buf[128] = {0};
  ReadAnalysisParameter(glbParam->FILE_SOFT_CODED_VALUES, "COMPUTE_LAYER_MASK", "string", compute_layer_mask_buf, sizeof(compute_layer_mask_buf));
  compute_layer_mask.assign(compute_layer_mask_buf);

  GetMem_cloudProfiles((strcGlobalParameters *)glbParam);

  GetMem_indxMol((strcGlobalParameters *)glbParam);
}

CLidar_Operations::~CLidar_Operations()
{
  delete[] dummy;
  delete[] pr_misc;
  delete[] pr2_i;
  delete[] prS;
  delete[] errRMS_Bias;
  delete[] b_i;
  delete[] coeff;
}

void CLidar_Operations::BiasCorrection(double *pr, strcGlobalParameters *glbParam, CMolecularData *oMolData) 
{
  if ((strcmp(glbParam->BkgCorrMethod, "MEAN") == 0) || (strcmp(glbParam->BkgCorrMethod, "mean") == 0))
  {
    printf("| Mean Bias Correction Applied |\t\n") ;
    Bias_Substraction_Mean((double *)pr, (strcMolecularData*)&oMolData->dataMol, (strcGlobalParameters *)glbParam, (double *)pr);
  }
  else if ((strcmp(glbParam->BkgCorrMethod, "FIT") == 0) || (strcmp(glbParam->BkgCorrMethod, "fit") == 0))
    Bias_Substraction_MolFit((CMolecularData*)oMolData, (const double *)pr, (strcGlobalParameters *)glbParam, (double *)pr);

  else if ((strcmp(glbParam->BkgCorrMethod, "AUTO") == 0) || (strcmp(glbParam->BkgCorrMethod, "auto") == 0)) 
  {
    printf("| Auto Bias Correction Applied |\t\n") ;
    double Bias_Pr;
    Bias_Substraction_Auto((double *)pr, (CMolecularData*)oMolData, (strcGlobalParameters *)glbParam, (double *)pr, (double *)&Bias_Pr);
  }
  else if ((strcmp(glbParam->BkgCorrMethod, "PRE_TRIGGER") == 0) || (strcmp(glbParam->BkgCorrMethod, "pre_trigger") == 0)) 
  {
    printf("| Pre-Trigger Bias Correction Applied |\t\n") ;
    if (glbParam->is_Dark_Current_Loaded == true)
      Bias_Substraction_Pre_Trigger( (double *)pr, (strcGlobalParameters *)glbParam, (double *)pr);
    else
      Bias_Substraction_Pre_Trigger( (double *)pr, (strcGlobalParameters *)glbParam, (double *)pr);
  }
  else 
  {
    printf("\n CLidar_Operations::BiasCorrection(): BkgCorrMethod = %s but MEAN method is used.' \n", glbParam->BkgCorrMethod);
    Bias_Substraction_Mean((double *)pr, (strcMolecularData*)&oMolData->dataMol, (strcGlobalParameters *)glbParam, (double *)pr);
  }
  // printf( "\nBias Correction ====> \n"
  //         "    dataMol->last_Indx_Bkg_Low= %d\n"
  //         "    dataMol->last_Indx_Bkg_High= %d\n", oMolData->dataMol.last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel], 
  //         oMolData->dataMol.last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] ) ;
}

void CLidar_Operations::Bias_Substraction_Auto(double *pr, CMolecularData *oMolData, strcGlobalParameters *glbParam, double *pr_noBias, double *Bias_Pr) 
{
  if (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] < 0)
    Find_Max_Mol_Range((double *)pr, (strcMolecularData*)&oMolData->dataMol,(strcGlobalParameters *)glbParam,(int)avg_Points_Cloud_Mask);

  if ((oMolData->dataMol.last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] > 0) && (oMolData->dataMol.last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] > 0) &&
      (oMolData->dataMol.last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] > 0) && (oMolData->dataMol.last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] > 0))
  {
    // FIRST BIAS GUESS OBTAINED FROM THE MEAN IN THE RANGES dataMol->last_Indx_Bkg_Low - dataMol->last_Indx_Bkg_High
    // AND dataMol->last_Indx_Mol_Low - dataMol->last_Indx_Mol_High ARE USED FOR OBTAINING THE MEAN VALUE AT THOSE RANGES.
    *Bias_Pr = 0.0;
    for (int j = oMolData->dataMol.last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel]; j <= oMolData->dataMol.last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel]; j++)
      *Bias_Pr = *Bias_Pr + pr[j];
    *Bias_Pr = *Bias_Pr / (oMolData->dataMol.last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] - oMolData->dataMol.last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] + 1);
    
    printf("\n CLidar_Operations::Bias_Substraction_Auto() ==> MEAN METHOD IS " "USED ==> bias= %lf.\n", *Bias_Pr);
    /*
                    double 	b_ref_max = 0.0 ;
                    double 	b_ref_min = 0.0 ;
                    double 	b_step    = 0.0 ;

                    fitParam.indxInitFit = dataMol->last_Indx_Mol_Low  ;
                    fitParam.indxEndFit  = dataMol->last_Indx_Mol_High ;
                    fitParam.nFit	  	 = fitParam.indxEndFit - fitParam.indxInitFit +1 ;
                    b_ref_max = 1.5* *Bias_Pr ;
                    b_ref_min = 0.5* *Bias_Pr ; 
                    b_step	  = (b_ref_max - b_ref_min) /nBiasRes_Auto ;

                    for ( int s =0; s <nBiasRes_Auto; s++ )
                            b_i[s] = (double) b_ref_min + s *b_step ;
                    b_i[nBiasRes_Auto] = 0 ; // IN CASE OF UNBIASED LIDAR SIGNAL

                    for( int l=0 ; l< nLoopFindBias ; l++ )
                    {
                            for (int b =0; b <nBiasRes_Auto; b++)
                            {
                                    for ( int i =0 ; i <glbParam->nBins ; i++ )
                                    {
                                            pr_misc[i]  = pr[i] - b_i[b] ;
                                            pr2_i[i]       = pr_misc[i] * pow(glbParam->r[i], 2) ;
                                    }
                                    Fit( (double*)pr2_i, (double*)dataMol->pr2Mol, glbParam->nBins , "wOutB", "NOTall",
                                           (strcFitParam*)&fitParam, (double*)dummy ) ;
                                   errRMS_Bias[b] = fitParam.squared_sum_fit ;
                            }
                                    polyfitCoeff( (const double* const) b_i, (const double* const) errRMS_Bias,
                                                 (unsigned int ) nBiasRes_Auto, (unsigned int ) 2 , (double*) coeff ) ;
                                    *Bias_Pr = (double) -coeff[1] /(2*coeff[2]) ;

                                    b_ref_max = 1.5* (*Bias_Pr) ;
                                    b_ref_min = 0.5* (*Bias_Pr) ;
                                    b_step 	= (b_ref_max - b_ref_min) /nBiasRes_Auto ;
                                    for ( int b =0; b <nBiasRes_Auto; b++ )
                                        b_i[b] = (double) b_ref_min + b *b_step ; 
                    } // for( int l=0 ; l< nLoopFindBias ; l++ )
    */
  } // if 	( 	(dataMol->last_Indx_Bkg_Low >0) &&
    // (dataMol->last_Indx_Bkg_High >0) &&
  else if (( oMolData->dataMol.last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] < 0) && (oMolData->dataMol.last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] < 0) &&
           ( oMolData->dataMol.last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] > 0) && (oMolData->dataMol.last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] > 0))
  { // IF ONLY MOLECULAR PROFILES WERE DETECTED: THE BIAS IS OBTAINED FROM THE PRE-TRIGGER OR RAYLEIGH FIT
    if (glbParam->indxOffset[glbParam->chSel] > 30)
    {
      *Bias_Pr = bias_pre_trigger;
      printf("\n CLidar_Operations::Bias_Substraction_Auto() ==> PRE-TRIGGER METHOD IS USED FOR BIAS CORRECTION ==> bias= %lf.\n", *Bias_Pr);
    }
    else
    {
        if (strcmp(glbParam->exeFile, "./lpp1") == 0)
          oMolData->Fill_dataMol_L1((strcGlobalParameters *)glbParam);
        else if (strcmp(glbParam->exeFile, "./lpp2") == 0)
          oMolData->Fill_dataMol_L2((strcGlobalParameters *)glbParam);
        else 
        {
          printf("\n\nCLidar_Operations::Bias_Substraction_Auto(...): Error: Unknown executable file name: %s\n", glbParam->exeFile);
          exit(1);
        }

      fitParam.indxInitFit = oMolData->dataMol.last_Indx_Mol_Low [glbParam->evSel][glbParam->chSel] ;
      fitParam.indxEndFit  = oMolData->dataMol.last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] ;
      fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;

      Fit((double*)pr, (double*)oMolData->dataMol.pr2Mol[0], glbParam->nBins, "wB", "NOTall", (strcFitParam*)&fitParam, (double*)dummy);
  //? Fit((double*)pr, (double*)oMolData->dataMol.pr2Mol[glbParam->chSel], glbParam->nBins, "wOutB", "NOTall", (strcFitParam*)&fitParam, (double*)dummy);
      *Bias_Pr = fitParam.b;
      printf("\n CLidar_Operations::Bias_Substraction_Auto() ==> RAYLEIGH-FIT METHOD IS USED FOR BIAS DETECTION (bias= %lf).\nCheck the lidar signal for possibles distortions.", *Bias_Pr);
    }
  }
  else
  { // LIDAR SIGNAL CORRUPTED, ALL DATA FILLED WITH ZEROS
    *Bias_Pr = 0.0;
    printf("\n CLidar_Operations::Bias_Substraction_Auto() - NO BIAS IS SUBSTRACTED, POSSIBLE DAMAGED SIGNAL.\n");
  }

  for (int i = 0; i < glbParam->nBins_Ch_eff[glbParam->chSel]; i++)
    pr_noBias[i] = (pr[i] - *Bias_Pr);
}

/*
void CLidar_Operations::Find_Max_Range(double *pr, strcMolecularData *dataMol, strcGlobalParameters *glbParam) 
{
  dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] = -1;
  dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] = -1;
  dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] = -1;
  dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] = -1;

  double R2_Max_Range = 0.3; // winzize = 3000 m --> este es el valor que se usa
                             // en el programa de matlab para SNR=1
  int winSize = (int)round(3000 / glbParam->dr);

  int indxInit_Search;
  if (dataMol->z_Mol_Max > glbParam->r[glbParam->nBins_Ch[glbParam->chSel]])
    indxInit_Search = glbParam->nBins_Ch[glbParam->chSel] - 1;
  else
    indxInit_Search = round(dataMol->z_Mol_Max / glbParam->dr);

  indxInit_Search = round(25000 / glbParam->dr);
  printf("\nFind_Max_Range() ==> indxInit_Search= %d \n", indxInit_Search);

  for (int i = indxInit_Search; i >= (glbParam->indxInitSig + winSize); i--) 
  {
    fitParam.indxEndFit = i;
    fitParam.indxInitFit = fitParam.indxEndFit - winSize;
    fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
    fitParam.indxMidFit = (int)round((fitParam.indxInitFit + fitParam.indxEndFit) / 2);

    memset((double *)dummy, 0, sizeof(double) * glbParam->nBins_Ch[glbParam->chSel]);
    RayleighFit((double*)pr, (double*)dataMol->prMol[glbParam->indxCh_to_process], glbParam->nBins_Ch[glbParam->chSel], (strcFitParam *)&fitParam, (double *)dummy);
    // Fit( (double*)pr, (double*)dataMol->prMol, glbParam->nBins_Ch[glbParam->chSel] , "wB", "NOTall", (strcFitParam*)&fitParam, (double*)dummy ) ; 
    // if ( i==(glbParam->nBins_Ch[glbParam->chSel] -1) ) 	
    //  printf("\n Find_Max_Range(1) --> fitParam.indxInitFit= %d  fitParam.indxEndFit= %d  fitParam.R2= %lf", fitParam.indxInitFit, fitParam.indxEndFit, fitParam.R2 ) ;

    // if ( (fitParam.R2 >R2_NO_Signal) && (dataMol->last_Indx_Bkg_Low <0) &&
    // (fitParam.m >0) )
    // {
    // 	count_R2_NO_Signal++ ;
    // 	if ( count_R2_NO_Signal ==1 )
    // 	{
    // 		dataMol->last_Indx_Bkg_Low  = fitParam.indxInitFit
    // ; 		dataMol->last_Indx_Bkg_High = glbParam->nBins_Ch[glbParam->chSel] -1 ;
    // 		// printf("\n Find_Max_Range(2) setting
    // dataMol->last_Indx_Bkg_Low -> fitParam.indxInitFit= %d
    // fitParam.indxEndFit= %d  fitParam.R2= %lf", fitParam.indxInitFit,
    // fitParam.indxEndFit, fitParam.R2 ) ;
    // 	}
    // }

    if ((fitParam.R2_adj > R2_Max_Range) && (dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] < 0) && (fitParam.m > 0)) 
    {
      dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] = fitParam.indxInitFit;
      dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] = fitParam.indxEndFit;
      dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] = round((dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] + glbParam->nBins_Ch[glbParam->chSel] - glbParam->indxOffset[glbParam->chSel]) / 2);
      dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] = glbParam->nBins_Ch[glbParam->chSel] - 1 - glbParam->indxOffset[glbParam->chSel];
      // printf("\n Find_Max_Range(3) setting dataMol->last_Indx_Mol_Low -> fitParam.indxInitFit= %d  fitParam.indxEndFit= %d  fitParam.R2= %lf", fitParam.indxInitFit, fitParam.indxEndFit, fitParam.R2 ) ;

      // IF THE BACKGROUND RANGE IS TOO SMALL, THEN IT IS NOT CONSIDERED. THIS HAPPENS WHEN THE MOLECULAR SIGNAL IS TOO CLOSE TO THE END OF THE RANGE AND NO CONSTANT BACKGROUND IS FOUND.
      if ((dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] - dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel]) < winSize) 
      {
        dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] = -1;
        dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] = -1;
      }
    }

    // if ( (dataMol->last_Indx_Mol_Low == dataMol->last_Indx_Bkg_Low) &&
    // (dataMol->last_Indx_Mol_Low >0) ) {   // IF THE FIRST FIT PRODUCE A R2
    // >R2_Max_Range (ALSO R2 >R2_NO_Signal) ==> IT ALREADY WENT INTO THE LAST
    // TWO if()... 	dataMol->last_Indx_Mol_Low  = fitParam.indxInitFit 	;
    // 	dataMol->last_Indx_Mol_High = fitParam.indxEndFit  	;
    // 	dataMol->last_Indx_Bkg_Low  = -1 ; 	dataMol->last_Indx_Bkg_High = -1
    // ;
    // 	// printf("\n Find_Max_Range(4) -> dataMol->last_Indx_Mol_Low ==
    // dataMol->last_Indx_Bkg_Low \n") ;
    // }

    if (dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] > 0) 
    {
      // printf("\n Find_Max_Range(5) ==> exiting with fitparam.R2_adj= %lf -- Max Range: %lf \n", fitParam.R2_adj, dataMol->last_Indx_Mol_High * glbParam->dzr ) ;
      break;
    }
  } // for ( int i = indxInit_Search ; i >=(glbParam->indxInitSig +winSize) ;
    // i-- )

  // if (dataMol->last_Indx_Mol_Low <round(glbParam->indxInitSig /glbParam->dzr)
  // ) 	dataMol->last_Indx_Mol_Low = *indxMaxRange ;

  // if( (dataMol->last_Indx_Mol_Low >0) && (dataMol->last_Indx_Mol_High>0) )
  // {
  // 	Remove_Cloud_Mol_Range( (double*)pr, (strcGlobalParameters*)glbParam,
  // (strcMolecularData*)dataMol ) ;

  // 	dataMol->last_Indx_Mol_High = dataMol->last_Indx_Mol_Low + winSize ; 	if
  // ( dataMol->last_Indx_Mol_High > (glbParam->nBins_Ch[glbParam->chSel] -1) )
  // 		dataMol->last_Indx_Mol_High =
  // glbParam->nBins_Ch[glbParam->chSel] -1 ;
  // }

  glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] = dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel];
  glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel] = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] * glbParam->dr;

  printf("CLidar_Operations::Find_Max_Range() --> ev: %d \n\t\t\t dataMol->last_Indx_Mol_Low[m]= %lf \t dataMol->last_Indx_Mol_High[m]= %lf \n\t\t\t dataMol->last_Indx_Bkg_Low[m]= %lf \t dataMol->last_Indx_Bkg_High[m]= %lf \n",
      glbParam->evSel, dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] * glbParam->dzr, dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] * glbParam->dzr, dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] * glbParam->dzr, dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] * glbParam->dzr);
} // void CLidar_Operations::Find_Max_Range( double *pr, double *prMol, strcGlobalParameters *glbParam )
*/

void CLidar_Operations::Find_Max_Mol_Range(double *pr, strcMolecularData *dataMol, strcGlobalParameters *glbParam, int avg_points) 
{
  dataMol->last_Indx_Mol_Low  [glbParam->evSel][glbParam->chSel] = (int)-1;
  dataMol->last_Indx_Mol_High [glbParam->evSel][glbParam->chSel] = (int)-1;
  dataMol->last_Range_Mol_Low [glbParam->evSel][glbParam->chSel] = (double)-1.0;
  dataMol->last_Range_Mol_High[glbParam->evSel][glbParam->chSel] = (double)-1.0;

  glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] = (int)   -1   ;
  glbParam->rEndSig_ev_ch   [glbParam->evSel][glbParam->chSel] = (double)-1.0 ;

  // IF THE BACKGROUND RANGES ARE SET IN AUTOMATIC MODE: RESET THE VARIABLES
  if ((glbParam->range_Bkg_Start < 0) || (glbParam->range_Bkg_Stop < 0) || (glbParam->range_Bkg_Start > glbParam->range_Bkg_Stop))
  { // BACKGROUND RANGES SET IN AUTOMATIC MODE AND MUST BE FILLED IN THIS METHOD
    dataMol->last_Indx_Bkg_Low  [glbParam->evSel][glbParam->chSel] = (int)-1;
    dataMol->last_Indx_Bkg_High [glbParam->evSel][glbParam->chSel] = (int)-1;
    dataMol->last_Range_Bkg_Low [glbParam->evSel][glbParam->chSel] = (double)-1.0;
    dataMol->last_Range_Bkg_High[glbParam->evSel][glbParam->chSel] = (double)-1.0;
  }
  else 
  { // BACKGROUND RANGES SET IN FIXED MODE. SET THE VALUES FROM THE CONFIGURATION FILE (ALREADY LOADED IN glbParam)
    dataMol->last_Range_Bkg_Low [glbParam->evSel][glbParam->chSel] = (double)glbParam->range_Bkg_Start;
    dataMol->last_Range_Bkg_High[glbParam->evSel][glbParam->chSel] = (double)glbParam->range_Bkg_Stop;
  }
  double bkg_mean = (double)0.0;
  double bkg_std = (double)0.0;

  // CHECK IF THE SIGNAL IS ALREADY BACKGROUND CORRECTED
  bkg_mean = (double)0.0;
  bkg_std = (double)0.0;

  // MEAN VALUE OF THE LAST 100 BINS
  for (int j = (glbParam->nBins_Ch_eff[glbParam->chSel] - 100); j <= glbParam->nBins_Ch_eff[glbParam->chSel]; j++)
    bkg_mean = bkg_mean + pr[j];
  bkg_mean = bkg_mean / 100;

  // STANDARD DEVIATION OF THE LAST 100 BINS
  for (int j = (glbParam->nBins_Ch_eff[glbParam->chSel] - 100); j <= glbParam->nBins_Ch_eff[glbParam->chSel]; j++)
    bkg_std = bkg_std + (pr[j] - bkg_mean) * (pr[j] - bkg_mean);
  bkg_std = bkg_std / 100;
  bkg_std = sqrt(bkg_std);
  // CHECK IF THE BACKGROUND HAS BEEN ALREADY CORRECTED
  memset((double *)pr_misc, 0, sizeof(double) * glbParam->nBins_Ch[glbParam->chSel]);
  // if ( ((bkg_mean+bkg_std) >0) && ((bkg_mean-bkg_std) <0) ) // BACKGROUND ALREADY CORRECTED 	
  //  for ( int i=0 ; i<glbParam->nBins_Ch_eff[glbParam->chSel] ; i++ ) 	pr_misc[i] = (double) pr[i] ; else // BACKGROUND NOT CORRECTED
  for (int i = 0; i < glbParam->nBins_Ch_eff[glbParam->chSel]; i++)
    pr_misc[i] = (double)(pr[i] - bkg_mean);

  memset((double *)prS, 0, sizeof(double) * glbParam->nBins_Ch[glbParam->chSel]);
  if (avg_points > 1)
    smooth((double *)pr_misc, (int)0, (int)(glbParam->nBins_Ch_eff[glbParam->chSel] - 1), (int)avg_points, (double *)prS);
  else
    for (int i = 0; i < glbParam->nBins_Ch_eff[glbParam->chSel]; i++)
      prS[i] = (double)pr_misc[i];

  findIndxFirstNeg( (double *)prS, (int)glbParam->indxInitSig, (int)(glbParam->nBins_Ch_eff[glbParam->chSel] - 1), (int *)(&dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel]), (double *)&bkg_mean);

  glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] = dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] ;
  glbParam->rEndSig_ev_ch   [glbParam->evSel][glbParam->chSel] = glbParam->indxEndSig_ev_ch [glbParam->evSel][glbParam->chSel] * glbParam->dr ;

  dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel]   = (int)dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] - (int)round(1000 / glbParam->dr);
  dataMol->last_Range_Mol_High[glbParam->evSel][glbParam->chSel] = (double)(dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] * glbParam->dzr);

  if ((glbParam->range_Bkg_Start < 0) || (glbParam->range_Bkg_Stop < 0) || (glbParam->range_Bkg_Start > glbParam->range_Bkg_Stop)) 
  { // IF THE MAXIMUN RANGE IS SET AUTOMATICALLY ---> SET THE BACKGROUND LIMITS
    // CHECK THE ROOM BETWEEN NUMBERS OF BINS AND last_Indx_Mol_High
    if ((glbParam->nBins_Ch_eff[glbParam->chSel] - dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel]) > 100) 
    {
      glbParam->nBinsBkg = (glbParam->nBins_Ch_eff[glbParam->chSel] - dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel]) / 2;
      dataMol->last_Indx_Bkg_High [glbParam->evSel][glbParam->chSel] = glbParam->nBins_Ch_eff[glbParam->chSel] - 1;
      dataMol->last_Indx_Bkg_Low  [glbParam->evSel][glbParam->chSel] = dataMol->last_Indx_Bkg_High [glbParam->evSel][glbParam->chSel] - glbParam->nBinsBkg;
      dataMol->last_Range_Bkg_High[glbParam->evSel][glbParam->chSel] = dataMol->last_Indx_Bkg_High [glbParam->evSel][glbParam->chSel] * glbParam->dzr;
      dataMol->last_Range_Bkg_Low [glbParam->evSel][glbParam->chSel] = dataMol->last_Indx_Bkg_Low  [glbParam->evSel][glbParam->chSel] * glbParam->dzr;
      // printf( "\n CLidar_Operations::Find_Max_Mol_Range() (%lf)==>
      // last_Range_Bkg_Low= %lf  \t last_Range_Bkg_High= %lf\n",
      // 								dataMol->last_Range_Mol_High[glbParam->evSel][glbParam->chSel],
      // 								dataMol->last_Range_Bkg_Low[glbParam->evSel][glbParam->chSel],
      // dataMol->last_Range_Bkg_High[glbParam->evSel][glbParam->chSel] ) ;
    }
    else 
    {
      dataMol->last_Indx_Bkg_High [glbParam->evSel][glbParam->chSel] = -10;
      dataMol->last_Indx_Bkg_Low  [glbParam->evSel][glbParam->chSel] = -10;
      dataMol->last_Range_Bkg_High[glbParam->evSel][glbParam->chSel] = -10;
      dataMol->last_Range_Bkg_High[glbParam->evSel][glbParam->chSel] = -10;
      dataMol->last_Range_Bkg_Low [glbParam->evSel][glbParam->chSel] = -10;
      // printf( "\n CLidar_Operations::Find_Max_Mol_Range() ==> WARNING!!!:
      // Modulated lidar signal at the end of the range. MEAN method for
      // background correction is blocked." ) ;
    }
  } // if ( (glbParam->range_Bkg_Start <0) || (glbParam->range_Bkg_Stop <0) || (
    // glbParam->range_Bkg_Start > glbParam->range_Bkg_Stop ) )

  // printf( "\n CLidar_Operations::Find_Max_Mol_Range() ==>
  // rEndSig_ev_ch[%d][%d]= %lf", glbParam->evSel, glbParam->chSel,
  // glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel] ) ; printf( "\n
  // CLidar_Operations::Find_Max_Mol_Range() ==> (%d)
  // dataMol->last_Indx_Mol_High*dr= %lf \n", glbParam->chSel ,
  // dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel]* glbParam->dr
  // ) ;
} // void CLidar_Operations::Find_Max_Mol_Range( double *pr, strcMolecularData *dataMol, strcGlobalParameters *glbParam )

void CLidar_Operations::Find_Ref_Range( double *pr2_i, strcGlobalParameters *glbParam, strcMolecularData *dataMol, int *indxRef_Fernald_Start, int *indxRef_Fernald_Stop) 
{
  nWinSize = 0 ;
  for( int i=glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] ; i >glbParam->indxInitSig ; i--)
  { // SEARCH FOR THE TOP OF THE HIGHEST CLOUD
    if ( cloudProfiles[glbParam->evSel].clouds_ON[i] == BIN_CLOUD )
    {
      nWinSize = (int) round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - i) /3 ) ;
      break ;
    }
  }
  if ( nWinSize == 0 )
    nWinSize = (int) round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - glbParam->indxInitSig) /3 ) ;
  if ( nWinSize == 0 )
  {
    nWinSize = (int) 100 ;
    printf("\n\033[31mFind_Ref_Range --> WARNING: Window size forced to %d. Problems could happen during the procedure... \nCheck in the NetCDF file the health of the lidar signals (analog and photon-counting channels)\033[0m\n\n", nWinSize) ;
  }

  int   nSteps   = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - nWinSize +1 ;
  strcFitParam	fitParam  ; 
  double		*stdPr2 = (double*) new double  [nSteps] 	;
    for (int i = 0; i < nSteps; i++)  stdPr2[i] = DBL_MAX;
  memset( (double*)pr_misc, 0, sizeof(double)*glbParam->nBins) ;

  // FIND THE LOWEST MOLECULAR RANGES USING A WINDOWS OF nWinSize POINTS
  int indxMin_Std, minStd ;
  for( int i=glbParam->indxInitSig ; i <nSteps ; i++ )
  {
    fitParam.indxInitFit = i ;
    fitParam.indxEndFit  = fitParam.indxInitFit + nWinSize ;
    fitParam.nFit	    	 = fitParam.indxEndFit  - fitParam.indxInitFit +1 ;

      RayleighFit ( (double*)&pr2_i[0], (double*)&dataMol->pr2Mol_avg[glbParam->indxCh_to_process][0], fitParam.nFit, (strcFitParam*)&fitParam, (double*)pr_misc ) ;
      // RayleighFit ( (double*)&pr2_i[0], (double*)&dataMol->pr2Mol_avg[glbParam->chSel][0], fitParam.nFit, (strcFitParam*)&fitParam, (double*)pr_misc ) ;
      stdPr2[i] = fitParam.std ;
  }
  findIndxMin( (double*)stdPr2, (int)0, (int)(nSteps -1), (int*)&indxMin_Std, (double*)(&minStd) ) ;
  
  *indxRef_Fernald_Start = indxMin_Std + (int) round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]-indxMin_Std)/4.0 ) ;
  *indxRef_Fernald_Stop  = *indxRef_Fernald_Start + nWinSize ;
}

void CLidar_Operations::Layer_Mask(const double *pr, strcMolecularData *dataMol,  strcGlobalParameters *glbParam) 
{
  // pr IS ALREADY BACKGROUND CORRECTED
  if (avg_Points_Cloud_Mask > 1) 
  {
    smooth((double*)pr             , (int)0, (int)(glbParam->nBins - 1), (int)avg_Points_Cloud_Mask, (double *)prS);
    smooth((double*)glbParam->r    , (int)0, (int)(glbParam->nBins - 1), (int)avg_Points_Cloud_Mask, (double *)glbParam->r_avg);
    smooth((double*)dataMol->prMol [glbParam->indxCh_to_process], (int)0, (int)(glbParam->nBins - 1), (int)avg_Points_Cloud_Mask, (double*)dataMol->prMol_avg [glbParam->indxCh_to_process]) ;
    smooth((double*)dataMol->pr2Mol[glbParam->indxCh_to_process], (int)0, (int)(glbParam->nBins - 1), (int)avg_Points_Cloud_Mask, (double*)dataMol->pr2Mol_avg[glbParam->indxCh_to_process]) ;
  }
  else
  {
    for (int b = 0; b < glbParam->nBins; b++) 
    {
      prS[b]                                  = (double)pr[b] ;
      dataMol->prMol_avg [glbParam->indxCh_to_process][b] = dataMol->prMol [glbParam->indxCh_to_process ][b] ;
      dataMol->pr2Mol_avg[glbParam->indxCh_to_process][b] = dataMol->pr2Mol[glbParam->indxCh_to_process][b] ;
      glbParam->r_avg                     [b] = glbParam->r                     [b] ;
    }
  }
 
  if (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] <= 0) 
  {
    printf("\nLayer_Mask(): Finding last molecular ranges\n");
    Find_Max_Mol_Range((double *)prS, (strcMolecularData *)dataMol, (strcGlobalParameters *)glbParam, (int)0);
  }
  // GET THE REFERENCE-STANDARD DEVIATION FOR THE SIGNAL
  fitParam.indxInitFit = (int)round((glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] + glbParam->nBins_Ch[glbParam->chSel]) /2);
  fitParam.indxEndFit  = glbParam->nBins_Ch[glbParam->chSel] - 1  ;
  fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1 ;

  double  rayFit_gap_1 = 0.0 ;
  int     indx = 0 ;
  findIndxMax( (double*)&prS[0], (int)fitParam.indxInitFit, (int)fitParam.indxEndFit, (int*)&indx, (double*)&rayFit_gap_1 ) ;
  double  rayFit_gap_2 = 0.0 ;
  findIndxMin( (double*)&prS[0], (int)fitParam.indxInitFit, (int)fitParam.indxEndFit, (int*)&indx, (double*)&rayFit_gap_2 ) ;
  double rayFit_gap = rayFit_gap_1 + fabs( (long double) rayFit_gap_2)  ;

  // SET THE INITIAL FITTING RANGES FOR THE LAYER DETECTION ALGORITHM
  fitParam.indxEndFit  = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - deltaNorm;
  fitParam.indxInitFit = fitParam.indxEndFit - deltaNorm;
  fitParam.indxMidFit  = (int)round((fitParam.indxInitFit + fitParam.indxEndFit) / 2);
  fitParam.nFit        = fitParam.indxEndFit - fitParam.indxInitFit + 1;
  memset(cloudProfiles[glbParam->evSel].clouds_ON, 0, (sizeof(int) * glbParam->nBins));
  while (fitParam.indxInitFit >= glbParam->indxInitSig)
  {
    memset((double*)pr_misc, 0, sizeof(double)*glbParam->nBins);
    RayleighFit((double*)prS, (double*)dataMol->prMol_avg[glbParam->indxCh_to_process], glbParam->nBins, (strcFitParam*)&fitParam, (double*)pr_misc);

    for (int j = fitParam.indxInitFit; j < glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]; j++) 
    {
      if ( prS[j] > (pr_misc[j] + rayFit_gap * std_factor_layer_mask) )
        cloudProfiles[glbParam->evSel].clouds_ON[j] = (int)BIN_CLOUD;
    }
    fitParam.indxEndFit  = fitParam.indxEndFit - stepScanCloud; // glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]// - deltaNorm -i*stepScanCloud ;
    fitParam.indxInitFit = fitParam.indxEndFit - deltaNorm; // DELTA NOMALIZATION STABLISHED
    fitParam.indxMidFit  = (int)round((fitParam.indxInitFit + fitParam.indxEndFit) / 2);
    fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
    FilterThinClouds((strcGlobalParameters *)glbParam, (int *)cloudProfiles[glbParam->evSel].clouds_ON);
  }

  GetCloudLimits((strcGlobalParameters *)glbParam); // ONLY LIMITS OF THE CLOUDS, *NOT* PBL!!!!

  //! PBL HEIGH - START
  if (strcmp(glbParam->exeFile, "./lpp1") == 0) 
  {
    compute_pbl_mask.assign("NO");
    // compute_pbl_mask.assign("YES");
  }
  else if (strcmp(glbParam->exeFile, "./lpp2") == 0) 
  {
    compute_pbl_mask.assign("YES");
    fitParam.indxInitFit = (int)-10;
    fitParam.indxEndFit  = (int)-10;
    fitParam.indxMidFit  = (int)-10;
    fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
  }

  if (strcmp(compute_pbl_mask.c_str(), "YES") == 0) 
  {
    for (int j = 0; j < glbParam->nBins_Ch[glbParam->chSel]; j++)
      pr2_i[j] = (double)prS[j] * glbParam->r[j] * glbParam->r[j]; // RANGE CORRECTED LIDAR SIGNAL

    Get_PBL_Mask( (double*)pr2_i, (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol, (double)rayFit_gap ) ;

    FilterThinClouds((strcGlobalParameters *)glbParam, (int *)cloudProfiles[glbParam->evSel].clouds_ON);
    GetCloudLimits((strcGlobalParameters *)glbParam);
  } // if ( strcmp( strCompPBL.c_str(), "YES" ) ==0 )
  //! PBL HEIGH - END
 } // void CDataLevel_1::Layer_Mask( const double *pr, strcMolecularData *dataMol, strcGlobalParameters *glbParam )

void CLidar_Operations::GetCloudLimits(strcGlobalParameters *glbParam) 
{
  int maxCloud, indxMax;
  findIndxMax_void( (int *)&cloudProfiles[glbParam->evSel].clouds_ON[0], (const char *)"int", 0, (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]), (int *)&indxMax, (int *)&maxCloud);
  // ( maxCloud == 1 ) ? printf("\nThere *ARE* clouds at event number %d",
  // glbParam->evSel) : printf("\nThere are *NOT* clouds at event number %d",
  // glbParam->evSel) ;

  // BASIC CLOUDLESS SETTINGS
  memset(cloudProfiles[glbParam->evSel].indxInitClouds, 0, (sizeof(int) * NMAXCLOUDS));
  memset(cloudProfiles[glbParam->evSel].indxEndClouds, 0, (sizeof(int) * NMAXCLOUDS));
  memset(indxMol[glbParam->evSel].indxInicMol, 0, (sizeof(int) * MAX_MOL_RANGES));
  memset(indxMol[glbParam->evSel].indxEndMol, 0, (sizeof(int) * MAX_MOL_RANGES));
  cloudProfiles[glbParam->evSel].nClouds = 0; // USED AS INDEX AND THEN, AS TOTAL NUMBER.
  indxMol[glbParam->evSel].nMolRanges = 0; // USED AS INDEX AND THEN, AS TOTAL NUMBER.

  int *dco = (int *)malloc(sizeof(int) * glbParam->nBins);
  if (maxCloud == 1) // IF THERE ARE CLOUDS IN THE EVENT UNDER ANALYSIS --> GETS THEIRS LIMITS
  {
    memset((int *)dco, 0, (sizeof(int) * glbParam->nBins));

    for (int i = 0; i <= glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]; i++)
      dco[i] = (int)(cloudProfiles[glbParam->evSel].clouds_ON[i + 1] - cloudProfiles[glbParam->evSel].clouds_ON[i]);

    // CHECK CONSISTENCY --> nInicCloud = nEndCloud
    int nInicCloud = 0, nEndCloud = 0;
    for (int i = 0; i < glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - 1; i++)
    {
      if (dco[i] == (int)BIN_CLOUD)
        nInicCloud++;
      else if (dco[i] == (int)(-BIN_CLOUD))
        nEndCloud++;
    }

    int s = 0; // CHECK IF PBL WAS DETECTED
    sum_int((int *)&cloudProfiles[glbParam->evSel].clouds_ON[0], 0, glbParam->indxInitSig, (int *)&s);
    if (s == (glbParam->indxInitSig + 1))
      nInicCloud++;

    // if ( nInicCloud == nEndCloud ) // IN CASE OF CLOUDY PROFILE --> GET THEIR
    // LIMITS
    if (true) // IN CASE OF CLOUDY PROFILE --> GET THEIR LIMITS
    {
      // CLOUDS DETECTION
      for (int i = 0; i <= (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]); i++) 
      {
        if (cloudProfiles[glbParam->evSel].nClouds < NMAXCLOUDS) //! NO TIENE SENTIDO ESTO ACA
        {
          if (dco[i] == (int)BIN_CLOUD) // INIT CLOUD
          {
            cloudProfiles[glbParam->evSel].indxInitClouds[cloudProfiles[glbParam->evSel].nClouds] = i; // USED AS INDEX (INITIALIZED WITH 0) AND THEN, AS TOTAL NUMBER.
            for (int j = i; j <=glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]; j++) 
            {                        // SEARCH THE END OF THE CLOUD
              if (dco[j] == (int)(-BIN_CLOUD)) // END CLOUD
              {
                cloudProfiles[glbParam->evSel].indxEndClouds[cloudProfiles[glbParam->evSel].nClouds] = j - 1;
                cloudProfiles[glbParam->evSel].nClouds++; // COUNT CLOUDS
                i = j + 1;
                break;
              }
            }
          }
        }
      }
      indxMol[glbParam->evSel].nMolRanges = cloudProfiles[glbParam->evSel].nClouds + 1;
      // CLOUDS DETECTED --> MOLECULAR RANGES SETTINGS
      for (int i = 0; i < indxMol[glbParam->evSel].nMolRanges; i++) 
      {
        if (i == 0) 
        {
          indxMol[glbParam->evSel].indxInicMol[i] = 0;
          indxMol[glbParam->evSel].indxEndMol[i] = cloudProfiles[glbParam->evSel].indxInitClouds[i] - 1;
        } 
        else
        {
          indxMol[glbParam->evSel].indxInicMol[i] = cloudProfiles[glbParam->evSel].indxEndClouds[i - 1] + 1;
          if (i == (indxMol[glbParam->evSel].nMolRanges - 1))
            indxMol[glbParam->evSel].indxEndMol[i] = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel];
          else
            indxMol[glbParam->evSel].indxEndMol[i] = cloudProfiles[glbParam->evSel].indxInitClouds[i] - 1;
        }
      }
    } // if ( nInicCloud == nEndCloud )
    else
    {
      printf("\033[31m\nGetCloudLim(...) --> Inconsistent cloud profile detected (nInicCloud: %d, nEndCloud: %d) \n\033[0m", nInicCloud, nEndCloud);
    }
  } // if ( maxCloud ==1 ) // IF THERE ARE CLOUDS --> GETS THEIRS LIMITS
  else // NO CLOUDS DETECTED
  {
    cloudProfiles[glbParam->evSel].nClouds = 0;
    indxMol[glbParam->evSel].nMolRanges = 1;

    // MOLECULAR RANGES SETTINGS
    if (indxMol[glbParam->evSel].nMolRanges == 1)
    {
      double heightRef_Inversion_ASL, heightRef_Inversion_Start_ASL, heightRef_Inversion_Stop_ASL ;
      ReadAnalysisParameter(glbParam->FILE_PARAMETERS, "heightRef_Inversion_Start_ASL", "double", (int *)&heightRef_Inversion_Start_ASL);
      ReadAnalysisParameter(glbParam->FILE_PARAMETERS, "heightRef_Inversion_Stop_ASL", "double", (int *)&heightRef_Inversion_Stop_ASL);
      heightRef_Inversion_ASL = (fabs(heightRef_Inversion_Start_ASL) + fabs(heightRef_Inversion_Stop_ASL)) /2;
 
      indxMol[glbParam->evSel].indxRef = (int)round(heightRef_Inversion_ASL / glbParam->dzr);
      if (indxMol[glbParam->evSel].indxRef > (glbParam->nBins - 1))
        indxMol[glbParam->evSel].indxRef = glbParam->nBins - 10;

      for (int i = 0; i < NMAXCLOUDS; i++) 
      {
        cloudProfiles[glbParam->evSel].indxInitClouds[i] = 0;
        cloudProfiles[glbParam->evSel].indxEndClouds[i] = 0;
        indxMol[glbParam->evSel].indxInicMol[i] = 0;
        indxMol[glbParam->evSel].indxEndMol[i] =
            glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel];
      }
    } // if ( indxMol[glbParam->evSel].nMolRanges ==1 )
  }

  //! SEARCH FOR THE END OF THE PBL (FIRST CLOUD-FREE BIN)
  for (int i = 0; i <= glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]; i++)
  {
    if ( cloudProfiles[glbParam->evSel].clouds_ON[i] == (int)0 )
    {
      cloudProfiles[glbParam->evSel].indxEndPBL = (int)i;
      cloudProfiles[glbParam->evSel].rangeEndPBL = (double)i * glbParam->dr;
      break;
    }
  }

  // printf("\n\t CDataLevel_1::GetCloudLimits() " ) ;
  // printf("\n\t cloudProfiles[%d].nClouds: %d ", glbParam->evSel,
  // cloudProfiles[glbParam->evSel].nClouds ) ; printf("\n\t
  // cloudProfiles[%d].indxInitClouds[0]: %d ", glbParam->evSel,
  // cloudProfiles[glbParam->evSel].indxInitClouds[0] ) ; printf("\n\t
  // cloudProfiles[%d].indxEndClouds[0] : %d ", glbParam->evSel,
  // cloudProfiles[glbParam->evSel].indxEndClouds[0]  ) ; printf("\n\t
  // cloudProfiles[%d].indxEndPBL: %d "    , glbParam->evSel,
  // cloudProfiles[glbParam->evSel].indxEndPBL    ) ; printf("\n\t
  // cloudProfiles[%d].rangeEndPBL: %lf \n", glbParam->evSel,
  // cloudProfiles[glbParam->evSel].rangeEndPBL ) ;

  // printf("\n\t CORREGIR!! indxMol[%d].indxInicMol[0]: %d ", glbParam->evSel,
  // indxMol[glbParam->evSel].indxInicMol[0] ) ; printf("\n\t CORREGIR!!
  // indxMol[%d].indxEndMol [0]: %d ", glbParam->evSel,
  // indxMol[glbParam->evSel].indxEndMol[0]  ) ;
}

void CLidar_Operations::FilterThinClouds(strcGlobalParameters *glbParam, int *layer_mask) 
{
  int end = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel];
  int count = 0;
  int start_idx = -1;

  for (int i = 0; i < end; i++) 
  {
    if (layer_mask[i] == (int)BIN_CLOUD) 
    {
      if (start_idx == -1) 
      {
        start_idx = i;
      }
      count++;
    } 
    else 
    {
      if (start_idx != -1) 
      {
        if (count < CLOUD_MIN_THICK) 
        {
          for (int k = start_idx; k < i; k++) 
          {
            layer_mask[k] = (int)0;
          }
        }
        start_idx = -1;
        count = 0;
      }
    }
  }

  // Check the last run in case the array ends with a cloud
  if (start_idx != -1 && count < CLOUD_MIN_THICK) 
  {
    for (int k = start_idx; k < end; k++) 
    {
      layer_mask[k] = (int)0;
    }
  }
}

void CLidar_Operations::Get_PBL_Mask( double *pr2_i, strcGlobalParameters *glbParam, strcMolecularData *dataMol, double rayFit_gap) 
{
  // printf("\nGetting pbl\n") ;
  // DEFINE THE WINDOWS OF THE SCAN
  nWinSize = 0 ;
  for( int i=glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] ; i >glbParam->indxInitSig ; i--)
  {
    if ( cloudProfiles[glbParam->evSel].clouds_ON[i] == BIN_CLOUD )
    {
      nWinSize = (int) round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - i) /3 ) ;
      break ;
    }
  }
  if ( nWinSize == 0 )
    nWinSize = (int) round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - glbParam->indxInitSig) /3 ) ;

  int   nSteps   = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - nWinSize +1 ;
  strcFitParam	fitParam  ; 
  double		*stdPr2	    		= (double*) new double  [nSteps] 	        ; for (int i = 0; i < nSteps; i++)  stdPr2[i] = DBL_MAX;
  // double 		*prFit          = (double*) new double  [glbParam->nBins]	; memset( (double*)prFit, 0, sizeof(double)*glbParam->nBins ) ;
  memset( (double*)pr_misc, 0, sizeof(double)*glbParam->nBins) ;

  // FIND THE LOWEST MOLECULAR RANGES USING A WINDOWS OF nWinSize
  int indxMin_Std, minStd ;
  for( int i=glbParam->indxInitSig ; i <nSteps ; i++ )
  {
    fitParam.indxInitFit = i ;
    fitParam.indxEndFit  = fitParam.indxInitFit + nWinSize ;
    fitParam.nFit	    	 = fitParam.indxEndFit  - fitParam.indxInitFit +1 ;

      RayleighFit ( (double*)&pr2_i[0], (double*)&dataMol->pr2Mol_avg[glbParam->indxCh_to_process][0], fitParam.nFit, (strcFitParam*)&fitParam, (double*)pr_misc ) ;
      stdPr2[i] = fitParam.std ;
  }
  findIndxMin( (double*)stdPr2, (int)0, (int)(nSteps -1), (int*)&indxMin_Std, (double*)(&minStd) ) ;
  
  // FIT THE LIDAR SIGNAL IN THE LOWEST MOLECULAR RANGE TO GET THE PBL MASK
  fitParam.indxInitFit = indxMin_Std+glbParam->indxInitSig ;
  fitParam.indxEndFit  = fitParam.indxInitFit + nWinSize   ;
  fitParam.nFit        = fitParam.indxEndFit  - fitParam.indxInitFit +1 ;
  // memset( (double*)prFit, 0, sizeof(double)*glbParam->nBins ) ;
  memset( (double*)pr_misc, 0, sizeof(double)*glbParam->nBins ) ;

  RayleighFit( (double*)&pr2_i[0], (double*)&dataMol->pr2Mol_avg[glbParam->indxCh_to_process][0], fitParam.indxInitFit+1, (strcFitParam*)&fitParam, (double*)pr_misc ) ;

  // MASKING THE PBL
  for (int i = glbParam->indxInitSig; i < fitParam.indxEndFit; i++) 
  {
    if (pr2_i[i] > (pr_misc[i] + rayFit_gap * std_factor_layer_mask ) )
      cloudProfiles[glbParam->evSel].clouds_ON[i] = (int)BIN_CLOUD;
    else
      cloudProfiles[glbParam->evSel].clouds_ON[i] = (int)0;
  }
  for (int i = 0; i <= glbParam->indxInitSig; i++)
    cloudProfiles[glbParam->evSel].clouds_ON[i] = (int)BIN_CLOUD;

} // Get_PBL_Mask

void CLidar_Operations::Remove_Bkg_Mol_Range(double *pr, strcGlobalParameters *glbParam, strcMolecularData *dataMol) 
{
  int nSteps = dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] - dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] + 1;

  strcFitParam fitParam;
  double *R2 = (double *)new double[nSteps];
  memset(R2, 0, (sizeof(double) * nSteps));
  int *indxRef_Stop = (int *)new int[nSteps];
  double *prFit = (double *)new double[glbParam->nBins];
  fitParam.indxEndFit = dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] ;
  fitParam.indxInitFit = dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] ;
  fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
  int i = 0;
  do {
      Fit((double *)&pr[0], (double*)&(dataMol->prMol[glbParam->indxCh_to_process][0]), fitParam.nFit, "wB", "NOTall", (strcFitParam *)&fitParam, (double *)prFit);
      R2[i] = fitParam.R2;
      indxRef_Stop[i] = fitParam.indxEndFit;
      // printf( "\nRange Stop[i]= %lf \t R2[i]= %lf",
      // indxRef_Stop[i]*glbParam->dr, R2[i] ) ;

      fitParam.indxEndFit = fitParam.indxEndFit - 1;
      fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
      i++;
  } while (i < (nSteps - 5));
  delete[] prFit;

  int indxMin_Std, minStd;
  findIndxMax((double *)R2, (int)0, (int)(nSteps - 1), (int *)(&indxMin_Std), (double *)(&minStd));

  // printf( "\nindxRef_Stop[%d]= %d", indxMin_Std, indxRef_Stop[indxMin_Std] ) ;
  dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] = indxRef_Stop[indxMin_Std];
}

// BIAS SUBSTRACTION METHODS
void CLidar_Operations::Bias_Substraction_Mean(double *sig, strcMolecularData *dataMol, strcGlobalParameters *glbParam, double *pr_noBias) 
{
  if ((glbParam->range_Bkg_Start < 0) || (glbParam->range_Bkg_Stop < 0) || (glbParam->range_Bkg_Start > glbParam->range_Bkg_Stop))
  {
    if (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] < 0)
      Find_Max_Mol_Range((double *)sig, (strcMolecularData *)dataMol, (strcGlobalParameters *)glbParam, (int)avg_Points_Cloud_Mask);
  }
  else
  { // BACKGROUND RANGE IS SET BY THE USER
    dataMol->last_Indx_Bkg_Low [glbParam->evSel][glbParam->chSel] = (int)round(glbParam->range_Bkg_Start / glbParam->dr);
    dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] = (int)round(glbParam->range_Bkg_Stop  / glbParam->dr);
  }
  double bkgMean = 0.0;

  // IF Find_Max_Mol_Range() DETECTED MODULATED SIGNAL AT THE END OF THE TRACK.
  // THE BIAS IS OBTAINED FROM THE FIT METHOD
  if ((dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] < 0) && (dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] < 0))
  {
    printf("\n\033[31m[WARNING] Bias_Substraction_Mean(): Inconsistencies detected in channel %d while detecting its maximum range.\033[0m\n", glbParam->chSel);
    printf("\033[31m          Results could be affected or the execution interrupted. Please check the lidar signal for this channel.\033[0m\n");
    // Bias_Substraction_MolFit((strcMolecularData*)dataMol, (const double*)sig, (strcGlobalParameters*)glbParam, (double*)pr_noBias);
    dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] = glbParam->nBins_Ch_eff[glbParam->chSel]-1 ;
    dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel]  = dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] - 500 ;
  }
  // else
  // { // CALCULATE THE MEAN VALUE OF THE BACKGROUND AND SUBSTRACT IT FROM THE SIGNAL.
    for (int j = dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel]; j <= dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel]; j++)
      bkgMean = bkgMean + sig[j];

    bkgMean = bkgMean / (dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel] - dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel] + 1);
    for (int i = 0; i < glbParam->nBins_Ch_eff[glbParam->chSel]; i++)
      pr_noBias[i] = (double)(sig[i] - bkgMean);
  // }
  // printf("\n CLidar_Operations::Bias_Substraction_Mean() -> biasMean= %lf",
  // bkgMean ) ; printf("\n CLidar_Operations::Bias_Substraction_Mean()[%d][%d]
  // -> dataMol->last_Indx_Bkg_Low[m]= %lf \t dataMol->last_Indx_Bkg_High[m]=
  // %lf \n", glbParam->evSel, glbParam->chSel,
  // dataMol->last_Indx_Bkg_Low[glbParam->evSel][glbParam->chSel]
  // *glbParam->dzr,
  // dataMol->last_Indx_Bkg_High[glbParam->evSel][glbParam->chSel]
  // *glbParam->dzr ) ;
}

// ! ELIMINAR!!!!
void CLidar_Operations::Bias_Substraction_MolFit(CMolecularData *oMolData, const double *prEl, strcGlobalParameters *glbParam, double *pr_no_DarkCur) 
{
  if ((glbParam->range_Bkg_Start < 0) || (glbParam->range_Bkg_Stop < 0) || (glbParam->range_Bkg_Start > glbParam->range_Bkg_Stop)) 
  {
    if (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] < 0)
      Find_Max_Mol_Range((double *)prEl, (strcMolecularData*)&oMolData->dataMol, (strcGlobalParameters *)glbParam, (int)avg_Points_Cloud_Mask);
  } 
  else 
  {
    // BACKGROUND RANGE IS SET BY THE USER. RUN Find_Max_Mol_Range() FOR FILLING
    // THE VARIABLES dataMol->last_Indx_Bkg_Low dataMol->last_Indx_Bkg_High
    if (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] < 0)
      Find_Max_Mol_Range((double *)prEl, (strcMolecularData*)&oMolData->dataMol, (strcGlobalParameters *)glbParam, (int)avg_Points_Cloud_Mask);
    oMolData->dataMol.last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel]  = (int)round(glbParam->range_Bkg_Start / glbParam->dr);
    oMolData->dataMol.last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] = (int)round(glbParam->range_Bkg_Stop / glbParam->dr);
  }

  double Bias_Pr = 0.0;

  if ((oMolData->dataMol.last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] < 0) && (oMolData->dataMol.last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] < 0))
    Bias_Substraction_Auto((double *)prEl, (CMolecularData*)oMolData, (strcGlobalParameters *)glbParam, (double *)pr_no_DarkCur, (double *)&Bias_Pr);
  else 
  {
    fitParam.indxInitFit = oMolData->dataMol.last_Indx_Mol_Low [glbParam->evSel][glbParam->chSel];
    fitParam.indxEndFit  = oMolData->dataMol.last_Indx_Mol_High[glbParam->evSel][glbParam->chSel];
    fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
    // printf("\nBias_Substraction_MolFit() ==> fitParam.indxInitFit[m]= %lf \t fitParam.indxEndFit[m]= %lf \n", fitParam.indxInitFit *glbParam->dzr, fitParam.indxEndFit*glbParam->dzr ) ;

    Fit((double *)prEl,(double*)&oMolData->dataMol.prMol[glbParam->indxCh_to_process], oMolData->dataMol.nBins, "wB", "NOTall", (strcFitParam *)&fitParam, (double *)dummy);
    for (int i = 0; i < glbParam->nBins_Ch_eff[glbParam->chSel]; i++)
      pr_no_DarkCur[i] = (double)(prEl[i] - fitParam.b);
  }
  printf("\n CLidar_Operations::Bias_Substraction_MolFit() -> bias= %lf.\n",
         fitParam.b);
}

void CLidar_Operations::Bias_Substraction_Pre_Trigger( double *sig, strcGlobalParameters *glbParam, double *pr_noBias) 
{
  for (int i = 0; i < (glbParam->nBins_Ch[glbParam->chSel] - glbParam->indxOffset[glbParam->chSel]); i++)
    pr_noBias[i] = (double)(sig[i] - bias_pre_trigger);

  // printf("\n CLidar_Operations::Bias_Substraction_Pre_Trigger() -> bias= %lf.\n",bias_pre_trigger);
}

void CLidar_Operations::Average_in_Time_Lidar_Profiles( strcGlobalParameters *glbParam, double ***dataFile, double ***dataFile_AVG, int *Raw_Data_Start_Time, int *Raw_Data_Stop_Time, int *Raw_Data_Start_Time_AVG, int *Raw_Data_Stop_Time_AVG) 
{
  printf("\n\n");
  for (int fC = 0; fC < glbParam->nEventsAVG; fC++) 
  {
    printf("Averaging in time Cluster Nº %d \n", fC);
    for (int c = 0; c < glbParam->nCh; c++) 
    {
      for (int b = 0; b < glbParam->nBins; b++) 
      {
        dataFile_AVG[fC][c][b] = (double)0.0;
        for (int t = 0; t < glbParam->numEventsToAvg; t++) 
        {
          dataFile_AVG[fC][c][b] = (double)dataFile_AVG[fC][c][b] +  dataFile[fC * glbParam->numEventsToAvg + t][c][b];
          if ((b == 0) && (c == 0)) 
          { // TIME IS *NOT* AVERAGED, ITS SAVED THE START AND END TIME OF EACH CLUSTER
            if (t == 0)
                Raw_Data_Start_Time_AVG[fC] = (long)Raw_Data_Start_Time[fC * glbParam->numEventsToAvg];
            if (t == (glbParam->numEventsToAvg - 1))
                Raw_Data_Stop_Time_AVG[fC] = (long)Raw_Data_Stop_Time[  fC * glbParam->numEventsToAvg + t];
          }
        }
        if (glbParam->DAQ_Type[c] == 0) // IF IS A PHOTON-CURRENT CHANNEL, THE SIGNALS HAVE TO BE AVERAGED
          dataFile_AVG[fC][c][b] = (double)(dataFile_AVG[fC][c][b] / glbParam->numEventsToAvg);
      } // for (int b = 0; b < glbParam->nBins; b++)
    } // for (int c = 0; c < glbParam->nCh; c++)

    for (int t = 0; t < glbParam->numEventsToAvg; t++) 
    {
      glbParam->aAzimuthAVG    [fC] = glbParam->aAzimuthAVG    [fC] + glbParam->aAzimuth   [fC * glbParam->numEventsToAvg + t] ;
      glbParam->aZenithAVG     [fC] = glbParam->aZenithAVG     [fC] + glbParam->aZenith    [fC * glbParam->numEventsToAvg + t] ;
      glbParam->temp_K_agl_AVG [fC] = glbParam->temp_K_agl_AVG [fC] + glbParam->temp_K_agl [fC * glbParam->numEventsToAvg + t] ;
      glbParam->pres_Pa_agl_AVG[fC] = glbParam->pres_Pa_agl_AVG[fC] + glbParam->pres_Pa_agl[fC * glbParam->numEventsToAvg + t] ;
    }
    glbParam->aAzimuthAVG    [fC] = glbParam->aAzimuthAVG    [fC] / glbParam->numEventsToAvg ;
    glbParam->aZenithAVG     [fC] = glbParam->aZenithAVG     [fC] / glbParam->numEventsToAvg ;
    glbParam->temp_K_agl_AVG [fC] = glbParam->temp_K_agl_AVG [fC] / glbParam->numEventsToAvg ;
    glbParam->pres_Pa_agl_AVG[fC] = glbParam->pres_Pa_agl_AVG[fC] / glbParam->numEventsToAvg ;
  } // for ( int fC=0 ; fC <glbParam->nEventsAVG ; fC++ )
}

void CLidar_Operations::GetStandarError( strcGlobalParameters *glbParam, double ***dataFile_corr, double ***dataFile_AVG, double ***data_File_std )
{
  if (data_File_std == nullptr)
    return;

  for (int fC = 0; fC < glbParam->nEventsAVG; fC++) 
  {
    for (int c = 0; c < glbParam->nCh; c++)
    {
      for (int b = 0; b < glbParam->nBins; b++) 
      {
        data_File_std[fC][c][b] = (double)0.0;
        if (glbParam->numEventsToAvg > 1)
        {
          for (int t = 0; t < glbParam->numEventsToAvg; t++)
          {
            if (glbParam->DAQ_Type[c] == 0)
            { // IF IT IS A PHOTON CURRENT CHANNEL, PERFORM THE STANDARD ERROR OF THE SIGNAL
              double diff = (double)dataFile_corr[fC * glbParam->numEventsToAvg + t][c][b] - (double)dataFile_AVG[fC][c][b];
              data_File_std[fC][c][b] += diff * diff ;
            }
          }
          if ( glbParam->DAQ_Type[c] == 0 ) // ANALOG CHANNEL --> GET THE STANDARD ERROR
            data_File_std[fC][c][b] = (double)sqrt( data_File_std[fC][c][b] / (glbParam->numEventsToAvg *(glbParam->numEventsToAvg - 1)) ) ;
          else if ( glbParam->DAQ_Type[c] == 1 ) // PHOTON COUNTING CHANNEL
            data_File_std[fC][c][b] = (double)sqrt( dataFile_AVG[fC][c][b] ) /glbParam->numEventsToAvg ; // dataFile_AVG[fC][c][b] -> SUM, NOT THE AVERAGE OF THE PHTONS
        }
        else 
          printf("\nErrors are not computed due to numEventsToAvg = %d in the setting file %s\n", glbParam->numEventsToAvg_PDL1, glbParam->FILE_PARAMETERS ) ;
      } // for (int b = 0; b < glbParam->nBins; b++)
    } // for (int c = 0; c < glbParam->nCh; c++)
  } // for (int fC = 0; fC < glbParam->nEventsAVG; fC++)
}

// VERSION CON LA APLICACION DE DARK CURRENT ANTES DE LAS DEMAS CORRECCIONES
void CLidar_Operations::Lidar_Signals_Corrections( strcGlobalParameters *glbParam, CMolecularData *oMolData, double **ovlp, double **data_Noise, double ***data_File_Lx, double ***pr_corr )
{
  ReadAnalysisParameter( (char*)glbParam->FILE_PARAMETERS, (const char*)"PHO_MAX_COUNT_MHz", (const char *)"double", (double *)&glbParam->PHO_MAX_COUNT_MHz);
  ReadAnalysisParameter( (char*)glbParam->FILE_PARAMETERS, (const char*)"BkgCorrMethod"    , (const char *)"string", (char*   )glbParam->BkgCorrMethod, sizeof(glbParam->BkgCorrMethod));

  for (int e = 0; e < glbParam->nEvents ; e++) // THE CORRECTIONS ARE ALWAYS APPLIED OVER THE RAW DATA (WITH glbParam->nEvents ELEMENTS)
  {
    glbParam->evSel = e;
    printf("\n\n\n====================================> Applying corrections to the lidar event number: %d/%d (zenith: %lf deg) <===========================\n", glbParam->evSel, (glbParam->nEvents - 1), glbParam->aZenith[e]);
    for (int c = 0; c < glbParam->nCh; c++) 
    {
      glbParam->chSel = (int)c;
      switch (glbParam->DAQ_Type[c]) 
      {
        case 0:
                printf("\n Channel: %02d - %04d nm - (Analog) - Correction Applied -------------------> ", c, glbParam->iLambda[c]);
                break;
        case 1:
                printf("\n Channel: %02d - %04d nm - (Photon Counting) - Correction Applied ----------> ", c, glbParam->iLambda[c]);
                break;
        case 2:
                printf("\n Channel: %02d - %04d nm - (Analog Squared) - Correction Applied -----------> ", c, glbParam->iLambda[c]);
                break;
        case 3:
                printf("\n Channel: %02d - %04d nm - (Photon Counting Squared) - Correction Applied --> ", c, glbParam->iLambda[c]);
                break;
        case 4:
                printf("\n Channel: %02d - %04d nm - (Power Meter) - Correction Applied --------------> ", c, glbParam->iLambda[c]);
                break;
        case 5:
                printf("\n Channel: %02d - %04d nm - (Overflow) - Correction Applied -----------------> ", c, glbParam->iLambda[c]);
                break;
      }; // switch ( glbParam->DAQ_Type[c] )

      // DARK CURRENT CORRECTIONS
      // -------------------------------------------------------------
      if (glbParam->is_Dark_Current_Loaded == true) 
      {
        printf("| Dark-current | ");
        for (int i = 0; i < glbParam->nBins; i++)
          pr_corr[e][c][i] = (double)(data_File_Lx[e][c][i] - data_Noise[c][i]);
      } 
      else 
      {
        for (int i = 0; i < glbParam->nBins; i++)
          pr_corr[e][c][i] = (double)data_File_Lx[e][c][i];
      }

      // OFFSET CORRECTIONS
      // ------------------------------------------------------------------------
      // PHOTON-CURRENT SIGNALS --> THE SIGNAL HAVE TO MOVE *BACKWARD*
      // glbParam->indxOffset[c] BINS
      printf("| Offset | ");
      if (glbParam->indxOffset[c] >= 0) // PRE-TRIGGER BIAS CORRECTION
      {
        if ((strcmp(glbParam->BkgCorrMethod, "PRE_TRIGGER") == 0) || (strcmp(glbParam->BkgCorrMethod, "pre_trigger") == 0) ||
            (strcmp(glbParam->BkgCorrMethod, "AUTO"       ) == 0) || (strcmp(glbParam->BkgCorrMethod, "auto"       ) ==0))
        { // BEFORE SHIFTING THE OFFSET, THE BIAS IS CALCULATED FROM THE PRE-TRIGGER REGION
          printf("| Pre-Trigger Bias Applied |\t\n") ;
          bias_pre_trigger = 0.0;
          for (int i = 0; i <= glbParam->indxOffset[c]; i++)
            bias_pre_trigger = bias_pre_trigger + (double)pr_corr[e][c][i];
          bias_pre_trigger = bias_pre_trigger / (glbParam->indxOffset[c] + 1);
        }
        // SHIFT THE SIGNAL glbParam->indxOffset[c] BINS TO THE LEFT
        for (int b = 0; b < glbParam->nBins_Ch_eff[c]; b++)
          pr_corr[e][c][b] = (double)pr_corr[e][c][b + glbParam->indxOffset[c]];
        for (int b = glbParam->nBins_Ch_eff[c]; b < glbParam->nBins_Ch[c]; b++)
          pr_corr[e][c][b] = (double)0.0;
      } // if (glbParam->indxOffset[c] >= 0)
      else  // glbParam->indxOffset[c] >=0 // PHOTON-COUNTING SIGNALS --> THE SIGNAL MUST BE SHIFTED glbParam->indxOffset[c] BINS TO THE RIGHT
      {
        for (int b = (glbParam->nBins_Ch[c] - 1); b >= (-1 * glbParam->indxOffset[c]); b--)
          pr_corr[e][c][b] = (double)pr_corr[e][c][b + glbParam->indxOffset[c]]; // pr_corr[e][c][b] = (double)evSig.pr_no_DarkCur[b + glbParam->indxOffset[c]] ;
        for (int b = 0; b < (-1 * glbParam->indxOffset[c]); b++)
          pr_corr[e][c][b] = (double)0.0;
      } // --------------------------------------------------------------------------------------------

      //! DESATURATION OF THE PHOTON COUNTING CHANNELS
      //! ------------------------------------------------
      if (glbParam->DAQ_Type[c] == 1)
      {
        // COUNTS TO MHZ
        for (int b = 0; b < glbParam->nBins; b++) // COUNTS TO MHZ
          pr_corr[e][c][b] = (double)(pr_corr[e][c][b] / (glbParam->numEventsToAvg * glbParam->nShots[c] * glbParam->tBin_us)); // [MHz]

        if (glbParam->PHO_MAX_COUNT_MHz < 0)
          printf("| Dead-Time Correction *NOT* applied (converted to MHz only due to PHO_MAX_COUNT_MHz<0) |\t");
        else
        {
          printf("| Dead-Time |  ");
          for (int b = 0; b < glbParam->nBins; b++)
            pr_corr[e][c][b] = (double)(pr_corr[e][c][b] / (1.0 - pr_corr[e][c][b] / glbParam->PHO_MAX_COUNT_MHz)); // Non-paralyzable correction
        }
      } // if (glbParam->DAQ_Type[c] == 1) --------------------------------------------------------------------------------------------

      if ((glbParam->DAQ_Type[c] == 0) || (glbParam->DAQ_Type[c] == 1))
      { // ANALOG OR PHOTON-COUNTING LIDAR SIGNALS DATA TYPES
        if (glbParam->is_Ovlp_Data_Loaded == true) 
        { // OVERLAP CORRECTION --------------------------------------------------------------
          printf("| Overlap |  ");
          for (int i = 0; i < glbParam->nBins; i++)
            pr_corr[e][c][i] = (double)((double)pr_corr[e][c][i] / (double)(ovlp[c][i]));
        }

        // BIAS CORRECTION
        BiasCorrection((double *)&pr_corr[e][c][0], (strcGlobalParameters *)glbParam, (CMolecularData*)oMolData);
      } // if ( (glbParam->DAQ_Type[c] == 0) || (glbParam->DAQ_Type[c] == 1) )
      // LOAD IN THE RETURNED VARIABLES pr_corr AND pr2 THE CORRECTED SIGNALS
      // for (int i = 0; i < glbParam->nBins; i++)
      //   pr2[e][c][i] = (double)pr_corr[e][c][i] * pow(glbParam->r[i], 2);
    } // for ( int c=0 ; c <glbParam->nCh ; c++ )
  } // for ( int e=0 ; e <glbParam->nEventsAVG ; e++ )b
}

void CLidar_Operations::Gluing_Procedure(strcGlobalParameters *glbParam, double ***data_File_L1) 
{
  // CHECK IF THE GLUING INFORMATION IS CORRECTLY SET
  if ((( glbParam->nIndxsToGlue_Low_AN == glbParam->nIndxsToGlue_High_PHO) && (glbParam->nIndxsToGlue_Low_AN > 0) && (glbParam->nIndxsToGlue_High_PHO > 0)) &&
      ((glbParam->MAX_TOGGLE_RATE_MHZ > 0) && (glbParam->MIN_TOGGLE_RATE_MHZ > 0) && (glbParam->MIN_TOGGLE_RATE_MHZ < glbParam->MAX_TOGGLE_RATE_MHZ))) 
  {
    printf("\n\n========================================> Fixed Values Gluing <================================================================================\n");
    for ( int c =0 ; c <glbParam->nIndxsToGlue_High_PHO ; c++ ) 
    {
      glbParam->chSel = c ;
      if ((glbParam->iLambda [glbParam->indx_gluing_Low_AN[c]] == glbParam->iLambda[glbParam->indx_gluing_High_PHO[c]]) &&
          (glbParam->DAQ_Type[glbParam->indx_gluing_Low_AN[c]] == 0) && (glbParam->DAQ_Type[glbParam->indx_gluing_High_PHO[c]] == 1)) 
      {
        glbParam->nPair_Ch_to_Glue = glbParam->nIndxsToGlue_Low_AN;
        for (int e = 0; e < glbParam->nEventsAVG; e++) 
        {
          glbParam->evSel = e;
          GluingLidarSignals((strcGlobalParameters*)glbParam, (double***)data_File_L1);
        }
      }
      else 
      {
        printf("\nGLUING: indexes %d of the gluing data do not correspond to the same wavelength and/or acquitition type.\n", c);
        printf("\t indx_Gluing_Low_AN[%d]   --> %d nm\n", c, glbParam->iLambda[glbParam->indx_gluing_Low_AN[c]]);
        printf("\t indx_Gluing_High_PHO[%d] --> %d nm\n", c, glbParam->iLambda[glbParam->indx_gluing_High_PHO[c]]);
      }
    } // for (int c =0; c <nIndxsToGlue_High_PHO ; c++)
  }
  else 
  {
    printf("\nGluing was *NOT* performed due to its configuration variables in: %s", glbParam->FILE_PARAMETERS);
    if (glbParam->nIndxsToGlue_Low_AN < 0)
      printf("\n\t Variable indx_Gluing_Low_AN is commented or not set in setting file.");
    if (glbParam->nIndxsToGlue_High_PHO < 0)
      printf("\n\t Variable indx_Gluing_High_PHO is commented or not set in setting file.");
    if ((glbParam->nIndxsToGlue_Low_AN != glbParam->nIndxsToGlue_High_PHO) && (glbParam->nIndxsToGlue_Low_AN > 0) && (glbParam->nIndxsToGlue_High_PHO > 0))
      printf("\n\t Different numbers of elements in the arrarys indx_Gluing_Low_AN and indx_Gluing_High_PHO");
    printf("\n\t NO gluing is applied for this analysis.\n\n");
  }
}

void CLidar_Operations::GluingLidarSignals(strcGlobalParameters *glbParam, double ***data_File_L1) 
{
  double MHz_Max, MHz_Min, a;
  int indx_MHz_Max, indx_MHz_Min;
  int indxs_fit[3]; // INDEXES TO PERFORM THE FIT FOR THE GLUING

  glbParam->nBinsBkg = 1000 ; //! ELIMINAR
  for (int c = 0; c < glbParam->nPair_Ch_to_Glue; c++) 
  {
    findIndxMin((double *)&data_File_L1[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][0], (glbParam->nBins_Ch[glbParam->chSel] - 1 - glbParam->nBinsBkg), (glbParam->nBins_Ch[glbParam->chSel] - 1), (int *)&indx_MHz_Min, (double *)&MHz_Min);
    findIndxMax((double *)&data_File_L1[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][0], 0, (glbParam->nBins_Ch[glbParam->chSel] - 1), (int *)&indx_MHz_Max, (double *)&MHz_Max);

    if ((MHz_Min <= glbParam->MIN_TOGGLE_RATE_MHZ) && (MHz_Max >= glbParam->MAX_TOGGLE_RATE_MHZ)) 
    {
      printf("Event= %d --> Gluing channels %d and %d (%d nm)", glbParam->evSel, glbParam->indx_gluing_Low_AN[c], glbParam->indx_gluing_High_PHO[c], glbParam->iLambda[glbParam->indx_gluing_High_PHO[c]]);
      // CORRECTED PHOTON COUNTING VALUES HIGHER THAN MAX_TOGGLE_RATE_MHZ
      memset(dummy, 0, (sizeof(double) * glbParam->nBins_Ch[glbParam->chSel]));
      for (int b = 0; b < glbParam->nBins_Ch[glbParam->chSel]; b++)
        dummy[b] = fabs(data_File_L1[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][b] - glbParam->MAX_TOGGLE_RATE_MHZ);
      findIndxMin((double *)&dummy[0], 0, indx_MHz_Max, (int *)&indxs_fit[0], (double *)&a); // indxs_fit[0] DISCARDED
      findIndxMin((double *)&dummy[0], indx_MHz_Max, (glbParam->nBins_Ch[glbParam->chSel] - 1), (int *)&indxs_fit[1], (double *)&a);

      // CORRECTED PHOTON COUNTING VALUES LOWER THAN MIN_TOGGLE_RATE_MHZ
      memset(dummy, 0, (sizeof(double) * glbParam->nBins_Ch[glbParam->chSel]));
      for (int b = 0; b < glbParam->nBins_Ch[glbParam->chSel]; b++)
        dummy[b] = fabs(data_File_L1[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][b] - glbParam->MIN_TOGGLE_RATE_MHZ);
      findIndxMin((double *)&dummy[0], indxs_fit[1], (glbParam->nBins_Ch[glbParam->chSel] - 1), (int *)&indxs_fit[2], (double *)&a);

      memset(dummy, 0, (sizeof(double) * glbParam->nBins));
      fitParam.indxInitFit = indxs_fit[1];
      fitParam.indxEndFit = indxs_fit[2];
      fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
      printf(" across %lf - %lf m\n", indxs_fit[1] * glbParam->dzr, indxs_fit[2] * glbParam->dzr);

      if (indxs_fit[1] < indxs_fit[2]) 
      {
        Fit((double *)&data_File_L1[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][0], (double *)&data_File_L1[glbParam->evSel][glbParam->indx_gluing_Low_AN[c]][0], glbParam->nBins_Ch[glbParam->chSel], "wB", "all", (strcFitParam *)&fitParam, (double *)dummy);
      }
      else 
      {
        printf("\nEvent= %d --> There is no fitting range to glue the channels %d and %d\n", glbParam->evSel, glbParam->indx_gluing_Low_AN[c], glbParam->indx_gluing_High_PHO[c]);
        indxs_fit[1] = indxs_fit[2] - 10; // ARBITRARY VALUE TO AVOID THE FITTING IN CASE THERE IS NO FITTING RANGE
      }

      // dummy: ANALOG SIGNAL FITTED TO THE PHOTON-COUNTING SIGNAL IN THE RANGES
      // indxs_fit[1]-indxs_fit[2]
      for (int b = 0; b < indxs_fit[1]; b++)
        data_File_L1[glbParam->evSel][glbParam->indx_gluing_Low_AN[c]][b] = (double)dummy[b];
      for (int b = indxs_fit[1]; b < glbParam->nBins_Ch[glbParam->chSel]; b++)
        data_File_L1[glbParam->evSel][glbParam->indx_gluing_Low_AN[c]][b] = (double)data_File_L1[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][b];

    } // if ( (MHz_Min <= glbParam->MIN_TOGGLE_RATE_MHZ) && (MHz_Max >=
      // glbParam->MAX_TOGGLE_RATE_MHZ) )
    else
      printf("\nEvent= %d --> There is no need to glue the channels %d and %d\n", glbParam->evSel, glbParam->indx_gluing_Low_AN[c], glbParam->indx_gluing_High_PHO[c]);
  } // for ( int c =0 ; c <glbParam->nPair_Ch_to_Glue ; c++ )
  printf("\n");
}

void CLidar_Operations::Find_Gluing_Ranges(strcGlobalParameters *glbParam, double ***pr_corr) 
{
  int scanWinSize = 500; // SIZE OF THE SCANNING WINDOW TO FIND THE FITTING
                         // RANGES FOR THE GLUING
  ReadAnalysisParameter((char *)glbParam->FILE_SOFT_CODED_VALUES, "winGluing", "int", (int *)&scanWinSize);

  memset(dummy, 0, (sizeof(double) * glbParam->nBins));
  for (int i = 0; i < glbParam->nBins; i++)
    dummy[i] = DBL_MAX;

  for (int c = 0; c < glbParam->nPair_Ch_to_Glue; c++) {
    for (int b = 0; b < glbParam->nBins_Ch[glbParam->chSel] - scanWinSize - 1; b++)
    {
      memset(dummy, 0, (sizeof(double) * glbParam->nBins));
      fitParam.indxInitFit = glbParam->indxInitSig + b;
      fitParam.indxEndFit = fitParam.indxInitFit + scanWinSize;
      fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;

      RayleighFit((double *)&pr_corr[glbParam->evSel][glbParam->indx_gluing_Low_AN[c]][0], (double *)&pr_corr[glbParam->evSel][glbParam->indx_gluing_High_PHO[c]][0], glbParam->nBins_Ch[glbParam->chSel], (strcFitParam *)&fitParam, (double *)dummy);

      dummy[b] = (double)fitParam.std;
    }
  }
  int indx_Min;
  double a;
  findIndxMin((double *)&dummy[0], 0, glbParam->nBins_Ch[glbParam->chSel] - 1, (int *)&indx_Min, (double *)&a);
  printf("\nBest fitting range for the gluing: %lf - %lf m\n", (glbParam->indxInitSig + indx_Min) * glbParam->dzr, (glbParam->indxInitSig + indx_Min + scanWinSize) * glbParam->dzr);
}

// ====================================================================================================================
// AUTOMATIC GLUING ALGORITHM (EARLINET Single Calculus Chain - SCC Part 1, Section 2.3 & Licel Manual Section 9.7)
// Reference 1: G. D'Amico et al., "EARLINET Single Calculus Chain - overview on methodology and strategy",
//              Atmos. Meas. Tech., 9, 491-507, 2016. doi:10.5194/amt-9-491-2016
//              - Section 2.3: "Gluing"
//              - Section 2.3.1: "First guess of the gluing region" (empirical thresholds on count rate)
//              - Section 2.3.2: "Optimal gluing region" (Slope test & Stability test, Fig. 3)
//              - Section 2.3.3: "Signals combination" (Eq. 15 for signal, Eq. 16 for error propagation)
// Reference 2: Licel GmbH, "Licel Manual: Analysis Example: Gluing Analog and Photon Counting Data", Section 9.7:
//              - Section 9.7.4: "The glueing algorithm" (Eq. 9.14: linear regression between PC and Analog)
//              - Section 9.7.5: "Gluing strategy" (Conditions: peak > max_toggle_rate, bkg < min_toggle_rate)
// ====================================================================================================================

/**
 * @brief Performs least-squares linear regression through the origin: y = K * x
 * 
 * Minimizes sum_{i} (y_i - K * x_i)^2 over the interval [startIdx, endIdx].
 * Evaluates the slope K and its standard error delta_K according to standard
 * linear regression through the origin (Taylor, 1997, Chapter 8).
 * 
 * Used for:
 *   - Scaling near-range signal Sn to far-range signal Sf: Sf = K * Sn (SCC Part 1, Sec. 2.3.2)
 *   - Subregion regressions in stability test: S1 = K1 * Sn, S2 = K2 * Sn (SCC Part 1, Eq. 14)
 * 
 * @param x Input independent variable (near-range signal Sn)
 * @param y Input dependent variable (far-range signal Sf)
 * @param startIdx Start index of interval (inclusive)
 * @param endIdx End index of interval (inclusive)
 * @param K Output slope / normalization factor K
 * @param delta_K Output standard deviation of slope K
 * @return true if fit succeeded, false if insufficient points or zero variance
 */
bool CLidar_Operations::LinearFitThroughOrigin(const double *x, const double *y, int startIdx, int endIdx, double &K, double &delta_K)
{
    int N = endIdx - startIdx + 1;
    if (N < 2)
        return false;

    double sum_xy = 0.0;
    double sum_xx = 0.0;

    for (int i = startIdx; i <= endIdx; i++)
    {
        sum_xy += x[i] * y[i];
        sum_xx += x[i] * x[i];
    }

    if (sum_xx <= 1e-20)
        return false;

    K = sum_xy / sum_xx;

    double RSS = 0.0;
    for (int i = startIdx; i <= endIdx; i++)
    {
        double res = y[i] - K * x[i];
        RSS += res * res;
    }

    // Residual variance with N-1 degrees of freedom (1 parameter estimated: K)
    double s2 = RSS / (double)(N - 1);
    delta_K = sqrt(s2 / sum_xx);

    return true;
}

/**
 * @brief Performs least-squares linear regression with intercept: y = k * x + c
 * 
 * Evaluates the slope k and its standard error delta_k according to standard
 * linear regression (Taylor, 1997, Chapter 8).
 * 
 * Used for:
 *   - Evaluating the slope of residuals R = K*Sn - Sf over range z: R = k * z (SCC Part 1, Sec. 2.3.2)
 *   - Slope test condition: |k| < m * delta_k (for N <= 30)
 *   - Curvature test condition: |k1 - k2| < m * sqrt(delta_k1^2 + delta_k2^2) (for N > 30, Eq. 13)
 * 
 * @param x Input independent variable (range / altitude z)
 * @param y Input dependent variable (residuals R)
 * @param startIdx Start index of interval (inclusive)
 * @param endIdx End index of interval (inclusive)
 * @param k Output slope k
 * @param delta_k Output standard deviation of slope k
 * @param intercept Output intercept c
 * @return true if fit succeeded, false if insufficient points or zero variance
 */
bool CLidar_Operations::LinearFitSlope(const double *x, const double *y, int startIdx, int endIdx, double &k, double &delta_k, double &intercept)
{
    int N = endIdx - startIdx + 1;
    if (N < 3)
        return false;

    double sum_x = 0.0;
    double sum_y = 0.0;
    for (int i = startIdx; i <= endIdx; i++)
    {
        sum_x += x[i];
        sum_y += y[i];
    }
    double mean_x = sum_x / N;
    double mean_y = sum_y / N;

    double S_xx = 0.0;
    double S_xy = 0.0;
    for (int i = startIdx; i <= endIdx; i++)
    {
        double dx = x[i] - mean_x;
        double dy = y[i] - mean_y;
        S_xx += dx * dx;
        S_xy += dx * dy;
    }

    if (S_xx <= 1e-20)
        return false;

    k = S_xy / S_xx;
    intercept = mean_y - k * mean_x;

    double RSS = 0.0;
    for (int i = startIdx; i <= endIdx; i++)
    {
        double pred = intercept + k * x[i];
        double res = y[i] - pred;
        RSS += res * res;
    }

    // Residual variance with N-2 degrees of freedom (2 parameters estimated: slope and intercept)
    double s2 = RSS / (double)(N - 2);
    delta_k = sqrt(s2 / S_xx);

    return true;
}

/**
 * @brief Automatic Gluing Algorithm based on EARLINET SCC Part 1 (D'Amico et al., 2016), Section 2.3.
 * 
 * Follows Figure 3 workflow diagram step-by-step:
 *   1. Check initial points N = points in [z0, z1] >= 15.
 *   2. Check linear correlation r of Sn and Sf in [z0, z1] >= r_th (typically 0.9).
 *   3. Slope test loop:
 *        Phase 1: i = 1, j = 0 (z0 fixed, z1 decreased in steps of delta_z)
 *        Phase 2: i = 0, j = 1 (z0 increased in steps of delta_z, z1 fixed)
 *        If N <= 30: Fit Sf = K*Sn, R = K*Sn - Sf, fit R = k*z, test |k| < m * delta_k.
 *        If N > 30:  Split I into I1 = I2, fit Sf = K*Sn & R = k*z in I1 and I2,
 *                    test |k1 - k2| < m * sqrt(delta_k1^2 + delta_k2^2) (Eq. 13).
 *   4. Stability test loop:
 *        Fit Sf = K*Sn in I -> S' = K*Sn.
 *        Split I into I1 = I2, fit Sf = K*Sn in I1 (K1, delta_K1) and I2 (K2, delta_K2).
 *        Test |K1 - K2| < n * sqrt(delta_K1^2 + delta_K2^2) (Eq. 14).
 *        If test fails, reduce boundaries: z0' += delta_z, z1' -= delta_z.
 *   5. Optimal region output and gluing point:
 *        zg = argmin_{z in [z0', z1']} (K*Sn(z) - Sf(z))^2 (Sec. 2.3.3).
 * 
 * @param Sn Near-range signal array (analog / photon-current)
 * @param Sf Far-range signal array (photon-counting)
 * @param range_m Altitude / range coordinate array in meters
 * @param nBins Total number of range bins
 * @param z0_initial First-guess lower range bin (z0)
 * @param z1_initial First-guess upper range bin (z1)
 * @param r_th Linear correlation threshold (typically 0.9)
 * @param delta_z Step size in bins with which gluing region is reduced (default 1)
 * @param m_slope Confidence limit for slope test (number of std devs, default 2.0)
 * @param n_stability Confidence limit for stability test (number of std devs, default 1.0)
 * @param out_zg Output: gluing point bin
 * @param out_z0_opt Output: optimal gluing region lower boundary bin
 * @param out_z1_opt Output: optimal gluing region upper boundary bin
 * @param out_K Output: optimal normalization factor K
 * @param out_dK Output: uncertainty delta_K of normalization factor
 * @return true if optimal gluing region was successfully found, false otherwise
 */
bool CLidar_Operations::Automatic_Gluing_SCC(
    const double *Sn, const double *Sf, const double *range_m, int nBins, int z0_initial, int z1_initial,
    double r_th, int delta_z, double m_slope, double n_stability,
    int &out_zg, int &out_z0_opt, int &out_z1_opt, double &out_K, double &out_dK )
{
    if (Sn == nullptr || Sf == nullptr || range_m == nullptr)
        return false;

    if (delta_z < 1)
        delta_z = 1;
    if (z0_initial < 0)
        z0_initial = 0;
    if (z1_initial >= nBins)
        z1_initial = nBins - 1;
    if (z0_initial >= z1_initial)
        return false;

    // Step 1: Number of points in initial first guess [z0, z1] (SCC Part 1, Fig. 3)
    int N = z1_initial - z0_initial + 1;
    if (N < 15)
    {
        printf("[SCC Automatic Gluing] Initial range [z0=%d, z1=%d] has N = %d < 15 points. Gluing stopped (SCC Fig. 3).\n",
               z0_initial, z1_initial, N);
        return false;
    }

    // Step 2: Linear correlation r of Sn and Sf within [z0, z1] (SCC Part 1, Fig. 3 & Sec. 2.3.2)
    double r = correlationCoefficient_dbl((double *)&Sn[z0_initial], (double *)&Sf[z0_initial], N);
    if (r < r_th)
    {
        printf("[SCC Automatic Gluing] Linear correlation r = %.4f < r_th = %.4f in initial range [%d, %d]. Gluing stopped (SCC Fig. 3).\n",
               r, r_th, z0_initial, z1_initial);
        return false;
    }

    // Step 3: Slope test (SCC Part 1, Fig. 3)
    // Initialization:
    // i = 1, j = 0 -> "z0 is fixed, z1 is decreased"
    // When N < 5: switch to i = 0, j = 1 -> "z0 is increased, z1 fixed"
    int i = 1;
    int j = 0;
    int z0_prime = z0_initial;
    int z1_prime = z1_initial;

    bool slope_passed = false;

    while (true)
    {
        N = z1_prime - z0_prime + 1;

        if (N < 5)
        {
            if (j == 1)
            {
                // Both sweep directions (decreasing z1, then increasing z0) failed to pass slope test
                printf("[SCC Automatic Gluing] Slope test failed for all tested subintervals (N < 5). Gluing stopped (SCC Fig. 3).\n");
                return false;
            }
            else
            {
                // Switch phase from "z0 fixed, z1 decreased" to "z0 increased, z1 fixed" (SCC Fig. 3)
                i = 0;
                j = 1;
                z0_prime = z0_initial + delta_z;
                z1_prime = z1_initial;
                continue;
            }
        }

        if (N <= 30)
        {
            // Case N <= 30:
            // 1. Linear fit Sf = K * Sn in I
            double K, delta_K;
            if (!LinearFitThroughOrigin(Sn, Sf, z0_prime, z1_prime, K, delta_K))
            {
                z0_prime += j * delta_z;
                z1_prime -= i * delta_z;
                continue;
            }

            // 2. Residuals R = K * Sn - Sf in I
            std::vector<double> R(N);
            std::vector<double> z(N);
            for (int idx = 0; idx < N; idx++)
            {
                int bin = z0_prime + idx;
                R[idx] = K * Sn[bin] - Sf[bin];
                z[idx] = range_m[bin];
            }

            // 3. Linear fit R = k * z in I
            double k, delta_k, c_intercept;
            if (!LinearFitSlope(z.data(), R.data(), 0, N - 1, k, delta_k, c_intercept))
            {
                z0_prime += j * delta_z;
                z1_prime -= i * delta_z;
                continue;
            }

            // 4. Decision: |k| < m * delta_k (SCC Fig. 3 & Sec. 2.3.2)
            if (fabs(k) < m_slope * delta_k)
            {
                slope_passed = true;
                break; // Slope test passed! Proceed to stability test
            }
            else
            {
                // Reduce region according to current search phase
                z0_prime += j * delta_z;
                z1_prime -= i * delta_z;
                continue;
            }
        }
        else // N > 30
        {
            // Case N > 30 (Curvature test, SCC Part 1, Eq. 13 & Fig. 3):
            // Split I into I1 = I2
            int N1 = N / 2;
            int N2 = N - N1;
            int I1_start = z0_prime;
            int I1_end   = z0_prime + N1 - 1;
            int I2_start = z0_prime + N1;
            int I2_end   = z1_prime;

            // Linear fit Sf = K * Sn in I1 and I2
            double K1, delta_K1, K2, delta_K2;
            if (!LinearFitThroughOrigin(Sn, Sf, I1_start, I1_end, K1, delta_K1) ||
                !LinearFitThroughOrigin(Sn, Sf, I2_start, I2_end, K2, delta_K2))
            {
                z0_prime += j * delta_z;
                z1_prime -= i * delta_z;
                continue;
            }

            // Residuals R = K * Sn - Sf in I1 and I2
            std::vector<double> R1(N1), z1_vals(N1);
            for (int idx = 0; idx < N1; idx++)
            {
                int bin = I1_start + idx;
                R1[idx] = K1 * Sn[bin] - Sf[bin];
                z1_vals[idx] = range_m[bin];
            }
            std::vector<double> R2(N2), z2_vals(N2);
            for (int idx = 0; idx < N2; idx++)
            {
                int bin = I2_start + idx;
                R2[idx] = K2 * Sn[bin] - Sf[bin];
                z2_vals[idx] = range_m[bin];
            }

            // Linear fit R = k * z in I1 and I2
            double k1, delta_k1, c1;
            double k2, delta_k2, c2;
            if (!LinearFitSlope(z1_vals.data(), R1.data(), 0, N1 - 1, k1, delta_k1, c1) ||
                !LinearFitSlope(z2_vals.data(), R2.data(), 0, N2 - 1, k2, delta_k2, c2))
            {
                z0_prime += j * delta_z;
                z1_prime -= i * delta_z;
                continue;
            }

            // Decision: |k1 - k2| < m * sqrt(delta_k1^2 + delta_k2^2) (SCC Part 1, Eq. 13)
            double delta_C = sqrt(delta_k1 * delta_k1 + delta_k2 * delta_k2);
            if (fabs(k1 - k2) < m_slope * delta_C)
            {
                slope_passed = true;
                break; // Slope test passed! Proceed to stability test
            }
            else
            {
                // Reduce region according to current search phase
                z0_prime += j * delta_z;
                z1_prime -= i * delta_z;
                continue;
            }
        }
    }

    if (!slope_passed)
        return false;

    // Step 4: Stability test (SCC Part 1, Fig. 3 & Eq. 14)
    double K_opt = 0.0, delta_K_opt = 0.0;
    bool stability_passed = false;

    while (true)
    {
        N = z1_prime - z0_prime + 1;
        if (N < 4) // Need at least 4 points to split into two halves of >= 2 points each
        {
            printf("[SCC Automatic Gluing] Stability test failed: region reduced to N < 4 points.\n");
            return false;
        }

        // 1. Linear fit Sf = K * Sn in I
        if (!LinearFitThroughOrigin(Sn, Sf, z0_prime, z1_prime, K_opt, delta_K_opt))
        {
            z0_prime += delta_z;
            z1_prime -= delta_z;
            continue;
        }

        // 2. Split I into I1 = I2
        int N1 = N / 2;
        int I1_start = z0_prime;
        int I1_end   = z0_prime + N1 - 1;
        int I2_start = z0_prime + N1;
        int I2_end   = z1_prime;

        // 3. Linear fit Sf = K * Sn in I1 and I2
        double K1, delta_K1, K2, delta_K2;
        if (!LinearFitThroughOrigin(Sn, Sf, I1_start, I1_end, K1, delta_K1) ||
            !LinearFitThroughOrigin(Sn, Sf, I2_start, I2_end, K2, delta_K2))
        {
            // Gluing regions are reduced: z0' = z0' + delta_z, z1' = z1' - delta_z (SCC Fig. 3)
            z0_prime += delta_z;
            z1_prime -= delta_z;
            continue;
        }

        // 4. Decision: |K1 - K2| < n * sqrt(delta_K1^2 + delta_K2^2) (SCC Part 1, Eq. 14)
        double delta_K_diff = sqrt(delta_K1 * delta_K1 + delta_K2 * delta_K2);
        if (fabs(K1 - K2) < n_stability * delta_K_diff)
        {
            stability_passed = true;
            break; // Stability test passed! Optimal gluing region confirmed.
        }
        else
        {
            // Gluing regions are reduced: z0' = z0' + delta_z, z1' = z1' - delta_z (SCC Fig. 3)
            z0_prime += delta_z;
            z1_prime -= delta_z;
            continue;
        }
    }

    if (!stability_passed)
        return false;

    // Step 5: Signals combination & Gluing point calculation (SCC Part 1, Sec. 2.3.3)
    // "calculating the gluing point (zg) as the range bin, within the optimal gluing region,
    // that minimizes the square differences of the signal Sn' = K*Sn and Sf"
    int zg = z0_prime;
    double min_sq_diff = -1.0;
    for (int b = z0_prime; b <= z1_prime; b++)
    {
        double diff = K_opt * Sn[b] - Sf[b];
        double sq_diff = diff * diff;
        if (min_sq_diff < 0.0 || sq_diff < min_sq_diff)
        {
            min_sq_diff = sq_diff;
            zg = b;
        }
    }

    out_zg     = zg;
    out_z0_opt = z0_prime;
    out_z1_opt = z1_prime;
    out_K      = K_opt;
    out_dK     = delta_K_opt;

    return true;
}

/**
 * @brief High-level Automatic Gluing Procedure called from LPP Level 1 and Level 2 processors.
 * 
 * Implements full gluing pipeline:
 *   - Parses gluing pairs from configuration file (indx_Gluing_Low_AN and indx_Gluing_High_PHO).
 *   - Supports parameter overrides via method arguments or config parameters:
 *       r_th, delta_z, m_slope, n_stability.
 *   - Validates acquisition channels (analog DAQ=0, photon-counting DAQ=1, matching wavelengths).
 *   - Verifies gluing necessity per Licel Manual Sec. 9.7.5:
 *       Peak count rate must exceed MAX_TOGGLE_RATE_MHZ and background must be below MIN_TOGGLE_RATE_MHZ.
 *   - Derives empirical first-guess range [z0, z1] (SCC Part 1, Sec. 2.3.1 & Licel Manual Sec. 9.7.4).
 *   - Executes Automatic_Gluing_SCC (Figure 3 workflow).
 *   - Performs signal combination (SCC Part 1, Eq. 15):
 *       S(z) = K * Sn(z) for z < zg;  S(z) = Sf(z) for z >= zg.
 *   - Performs error propagation (SCC Part 1, Eq. 16) if data_File_std is provided:
 *       Delta S(z) = sqrt((K * Delta Sn)^2 + (Sn * Delta K)^2) for z < zg;
 *       Delta S(z) = Delta Sf(z) for z >= zg.
 *   - Formats and prints extensive console output with final gluing ranges, gluing point,
 *     and toggle rates of the photon-current signal at start and end of gluing region and profile.
 */
void CLidar_Operations::Gluing_Procedure_Automatic (
    strcGlobalParameters *glbParam,
    double             ***data_File,
    double                r_th,
    int                   delta_z,
    double                m_slope,
    double                n_stability,
    double             ***data_File_std )
{
    // 1. Verify gluing configuration
    if ( glbParam->nIndxsToGlue_Low_AN <= 0 || glbParam->nIndxsToGlue_High_PHO <= 0 || glbParam->nIndxsToGlue_Low_AN != glbParam->nIndxsToGlue_High_PHO )
    {
        printf("\nAutomatic Gluing was *NOT* performed due to configuration variables in: %s", glbParam->FILE_PARAMETERS);
        if (glbParam->nIndxsToGlue_Low_AN < 0)
            printf("\n\t Variable indx_Gluing_Low_AN is commented or not set in settings file.");
        if (glbParam->nIndxsToGlue_High_PHO < 0)
            printf("\n\t Variable indx_Gluing_High_PHO is commented or not set in settings file.");
        if ((glbParam->nIndxsToGlue_Low_AN != glbParam->nIndxsToGlue_High_PHO) && (glbParam->nIndxsToGlue_Low_AN > 0) && (glbParam->nIndxsToGlue_High_PHO > 0))
            printf("\n\t Different numbers of elements in the arrays indx_Gluing_Low_AN and indx_Gluing_High_PHO.");
        printf("\n\t NO automatic gluing is applied for this analysis.\n\n");
        printf("\nExiting...\n");
        exit(1);
    }

    glbParam->nPair_Ch_to_Glue = glbParam->nIndxsToGlue_Low_AN;

    // Load default toggle rates if not configured or negative
    if (glbParam->MIN_TOGGLE_RATE_MHZ <= 0.0)
        glbParam->MIN_TOGGLE_RATE_MHZ = 0.5;
    if (glbParam->MAX_TOGGLE_RATE_MHZ <= 0.0)
        glbParam->MAX_TOGGLE_RATE_MHZ = 10.0;

    printf("\n\n============================================> Automatic Gluing (EARLINET SCC Part 1) <============================================\n");

    // Prepare temporary file to store automatic gluing output for NetCDF
    FILE *f_gluing = nullptr;
    if (glbParam->Path_File_Out != nullptr && strlen(glbParam->Path_File_Out) > 0)
    {
        std::string gluing_filename = std::string(glbParam->Path_File_Out) + "_gluing.txt";
        f_gluing = fopen(gluing_filename.c_str(), "w");
    }

    // Helper to write simultaneously to stdout and to f_gluing
    auto print_dual = [&](const std::function<void(FILE*)> &write_fn)
    {
        write_fn(stdout);
        if (f_gluing != nullptr)
        {
            write_fn(f_gluing);
            fflush(f_gluing);
        }
    };
    // Helper to find range bin where signal drops below threshold (with closest-bin fallback)
    // This helper function finds the altitude/range bin where a lidar signal drops below a specified threshold count rate 
    // (used by the EARLINET SCC gluing algorithm to determine the initial gluing boundaries 
    auto find_threshold_bin = [](const double *sig, int start_bin, int end_bin, double threshold) -> int 
    {
        for (int b = start_bin; b < end_bin; b++)
        {
            if (sig[b] <= threshold)
                return b;
        }
        // Fallback to bin with closest value
        int best_bin = -1;
        double min_diff = 1e30;
        for (int b = start_bin; b < end_bin; b++)
        {
            double diff = fabs(sig[b] - threshold);
            if (diff < min_diff)
            {
                min_diff = diff;
                best_bin = b;
            }
        }
        return best_bin;
    };

    for (int p = 0; p < glbParam->nPair_Ch_to_Glue; p++)
    {
        int ch_AN  = glbParam->indx_gluing_Low_AN[p];
        int ch_PHO = glbParam->indx_gluing_High_PHO[p];

        // Validate pair wavelength and DAQ types (Analog=0, Photon-Counting=1)
        if (!((glbParam->iLambda[ch_AN] == glbParam->iLambda[ch_PHO]) &&
              (glbParam->DAQ_Type[ch_AN] == 0) && (glbParam->DAQ_Type[ch_PHO] == 1)))
        {
            printf("\nGLUING: Pair index %d data do not correspond to matching wavelength and/or acquisition type.\n", p);
            printf("\t indx_Gluing_Low_AN[%d]   --> Ch %d: %d nm (DAQ %d)\n", p, ch_AN, glbParam->iLambda[ch_AN], glbParam->DAQ_Type[ch_AN]);
            printf("\t indx_Gluing_High_PHO[%d] --> Ch %d: %d nm (DAQ %d)\n", p, ch_PHO, glbParam->iLambda[ch_PHO], glbParam->DAQ_Type[ch_PHO]);
            continue;
        }

        int nBins = (glbParam->nBins_Ch != nullptr && glbParam->nBins_Ch[ch_AN] > 0) ? glbParam->nBins_Ch[ch_AN] : glbParam->nBins;
        int nBinsBkg = (glbParam->nBinsBkg > 0) ? glbParam->nBinsBkg : 1000;
        if (nBinsBkg >= nBins)
            nBinsBkg = nBins / 4;

        // Print summary table header
        print_dual([&](FILE *stream) 
        {
            fprintf(stream, "\n==========================================================================================================================================\n");
            fprintf(stream, " [AUTOMATIC GLUING RESULT - SUMMARY TABLE - EARLINET SCC Part 1, Sec. 2.3 & Licel Manual Sec. 9.7]\n");
            fprintf(stream, " Pair %d: Analog Ch %d (%d nm) & Photon-Counting Ch %d (%d nm)\n",
                    p, ch_AN, glbParam->iLambda[ch_AN], ch_PHO, glbParam->iLambda[ch_PHO]);
            fprintf(stream, "------------------------------------------------------------------------------------------------------------------------------------------\n");
            fprintf(stream, " Ev |  1st-Guess [bin, km]    |  Opt-Range [bin, km]    | zg (bin,km)  |       K +/- dK       |Sn*K(zg)| Sf(zg)|Sn*K(0)|SnK(end)| Status\n");
            fprintf(stream, "----+-------------------------+-------------------------+--------------+----------------------+--------+-------+-------+--------+---------\n");
        });

        for (int e = 0; e < glbParam->nEventsAVG; e++)
        {
            glbParam->evSel = e;
            glbParam->chSel = ch_AN;

            double *Sn = data_File[e][ch_AN];
            double *Sf = data_File[e][ch_PHO];
            double *Sn_std = (data_File_std != nullptr) ? data_File_std[e][ch_AN] : nullptr;
            double *Sf_std = (data_File_std != nullptr) ? data_File_std[e][ch_PHO] : nullptr;

            // Step 1: Check gluing necessity (Licel Manual Section 9.7.5):
            // 1. Peak count rate of dead-time corrected photon counting > max_toggle_rate
            // 2. Background count rate < min_toggle_rate
            int indx_MHz_Min = 0, indx_MHz_Max = 0;
            double MHz_Min = 0.0, MHz_Max = 0.0;
            findIndxMin(Sf, nBins - 1 - nBinsBkg, nBins - 1, &indx_MHz_Min, &MHz_Min);
            findIndxMax(Sf, 0, nBins - 1, &indx_MHz_Max, &MHz_Max);

            if (MHz_Max < glbParam->MAX_TOGGLE_RATE_MHZ)
            {
                print_dual([&](FILE *stream) {
                    fprintf(stream, "%3d |           --           |           --           |     --      |          --          |   --   |  --   |  --   |   --   | %-11s\n", e, "Skip:Peak");
                });
                continue;
            }
            if (MHz_Min > glbParam->MIN_TOGGLE_RATE_MHZ)
            {
                print_dual([&](FILE *stream) {
                    fprintf(stream, "%3d |           --           |           --           |     --      |          --          |   --   |  --   |  --   |   --   | %-11s\n", e, "Skip:Bkg");
                });
                continue;
            }

            // Step 2: First-guess gluing region [z0, z1] (SCC Part 1, Section 2.3.1):
            // Lower bound z0: threshold MAX_TOGGLE_RATE_MHZ starting from peak
            // Upper bound z1: threshold MIN_TOGGLE_RATE_MHZ starting from z0
            int z0 = find_threshold_bin(Sf, indx_MHz_Max, nBins, glbParam->MAX_TOGGLE_RATE_MHZ);
            int z1 = find_threshold_bin(Sf, (z0 > 0 ? z0 : indx_MHz_Max), nBins, glbParam->MIN_TOGGLE_RATE_MHZ);

            if (z0 < 0 || z1 <= z0 || z1 >= nBins)
            {
                print_dual([&](FILE *stream) 
                {
                    fprintf(stream, "%3d | [%4d,%4d]             |           --           |     --      |          --          |   --   |  --   |  --   |   --   | %-11s\n", e, z0, z1, "Invalid");
                });
                continue;
            }

            // Capture unscaled samples before gluing for summary table
            double orig_Sn_start = Sn[0];
            double orig_Sn_end   = Sn[nBins - 1];

            int out_zg = 0, out_z0_opt = 0, out_z1_opt = 0;
            double out_K = 0.0, out_dK = 0.0;

            // Execute automatic gluing algorithm (SCC Part 1, Section 2.3.2)
            bool success = Automatic_Gluing_SCC(  Sn, Sf, glbParam->r, nBins, z0, z1, r_th, delta_z, m_slope, n_stability, 
                                                  out_zg, out_z0_opt, out_z1_opt, out_K, out_dK );

            if (!success)
            {
                print_dual([&](FILE *stream) 
                {
                    fprintf(stream, "%3d | [%4d,%4d] %5.2f-%5.2f |           --           |     --      |          --          |   --   |  --   |  --   |   --   | %-11s\n",
                            e, z0, z1, glbParam->r[z0] / 1000.0, glbParam->r[z1] / 1000.0, "Fit Failed");
                });
                continue;
            }

            // Unscaled analog value and photon counting value at gluing point
            double orig_Sn_zg = Sn[out_zg];
            double Sf_zg      = Sf[out_zg];

            // Step 3: Error propagation (SCC Part 1, Section 2.3.3, Eq. 16)
            // Delta S(z) = sqrt((K * Delta Sn)^2 + (Sn * Delta K)^2) for z < zg;
            // Delta S(z) = Delta Sf(z)                               for z >= zg.
            if (Sn_std != nullptr && Sf_std != nullptr)
            {
                for (int b = 0; b < out_zg; b++)
                {
                    double term1 = out_K * Sn_std[b];
                    double term2 = Sn[b] * out_dK;
                    Sn_std[b] = sqrt(term1 * term1 + term2 * term2);
                }
                for (int b = out_zg; b < nBins; b++)
                {
                    Sn_std[b] = Sf_std[b];
                }
            }

            // Step 4: Signals combination (SCC Part 1, Section 2.3.3, Eq. 15)
            // S(z) = K * Sn(z) for z < zg;
            // S(z) = Sf(z)     for z >= zg.
            for (int b = 0; b < out_zg; b++)
            {
                Sn[b] = out_K * Sn[b];
            }
            for (int b = out_zg; b < nBins; b++)
            {
                Sn[b] = Sf[b];
            }

            // Step 5: Output summary row to both console and temporary file for NetCDF
            print_dual([&](FILE *stream) 
            {
                fprintf(stream, "%3d | [%4d,%4d] %5.2f-%5.2f | [%4d,%4d] %5.2f-%5.2f | %4d (%5.2f) |%9.3e +/- %8.2e|%8.2f|%7.2f|%7.2f|%8.2f| %-11s\n",
                        e, z0, z1, glbParam->r[z0] / 1000.0, glbParam->r[z1] / 1000.0,
                        out_z0_opt, out_z1_opt, glbParam->r[out_z0_opt] / 1000.0, glbParam->r[out_z1_opt] / 1000.0,
                        out_zg, glbParam->r[out_zg] / 1000.0,
                        out_K, out_dK,
                        orig_Sn_zg * out_K, Sf_zg,
                        orig_Sn_start * out_K, orig_Sn_end * out_K, "OK");
            });
        }

        // Print summary table footer
        print_dual([&](FILE *stream) 
        {
            fprintf(stream, "==========================================================================================================================================\n\n");
        });
    }

    if (f_gluing != nullptr)
    {
        fclose(f_gluing);
        f_gluing = nullptr;
    }
}

void CLidar_Operations::RayleighFit(double *sig, double *sigMol, int nBins, strcFitParam *fitParam, double *sigFit)
{
  prMean    = (double)0.0 ;
  prMolMean = (double)0.0 ;
  mean(sig   , fitParam->indxInitFit, fitParam->indxEndFit, &prMean   ) ;
  mean(sigMol, fitParam->indxInitFit, fitParam->indxEndFit, &prMolMean) ;

  for (int i = 0; i < nBins; i++)
    sigFit[i] = sigMol[i] * prMean / prMolMean;

  fitParam->squared_sum_fit = (double)0.0;
  for (int i = fitParam->indxInitFit; i <= fitParam->indxEndFit; i++)
    fitParam->squared_sum_fit = fitParam->squared_sum_fit + pow((sigFit[i] - sig[i]), 2); // RSS

  fitParam->var = (double)fitParam->squared_sum_fit / (fitParam->nFit - 1);
  fitParam->std = (double)sqrt(fitParam->var);

  fitParam->mean_sig = (double)0.0;
  fitParam->s = (double)0.0;
  sum((double *)sig, (int)fitParam->indxInitFit, (int)fitParam->indxEndFit, (double *)&fitParam->s);
  if (fitParam->s != 0) 
  {
    fitParam->mean_sig = (double)fitParam->s / fitParam->nFit;
    fitParam->squared_sum_sig_vs_Mean = (double)0.0;
    for (int b = fitParam->indxInitFit; b <= fitParam->indxEndFit; b++)
      fitParam->squared_sum_sig_vs_Mean = fitParam->squared_sum_sig_vs_Mean + pow((sig[b] - fitParam->mean_sig), 2); // TSS

    // R2: COEFFICIENT OF DETERMINATION = 1 - RSS/TSS
    // RSS = Residuals Squared Sum  = ( sig - sigFit   )^2 --> SQUARED SUM OF
    // THE ERROR OF THE MODEL TSS = Total Squares Sum      = ( sig - mean_sig
    // )^2 --> SQUARED SUM OF THE ERROR OF THE MEAN dfTSS = nFit -1 dfRSS = nFit
    // -2 -1 R2_adj = 1 - ( RSS / (nFit -2) ) / ( TSS / (nFit -1) )
    double dfTSS = (double)fitParam->nFit - 1;
    double dfRSS = (double)fitParam->nFit - 2 - 1;
    fitParam->R2 = (double)(fitParam->squared_sum_sig_vs_Mean - fitParam->squared_sum_fit) / fitParam->squared_sum_sig_vs_Mean  ;
    fitParam->R2_adj = (double)1 - ((fitParam->squared_sum_fit / dfRSS) / (fitParam->squared_sum_sig_vs_Mean / dfTSS))          ;
    fitParam->F = (double)(fitParam->squared_sum_sig_vs_Mean - fitParam->squared_sum_fit) / fitParam->squared_sum_fit           ;
  }
  else
  {
    fitParam->R2     = (double)0.0;
    fitParam->F      = (double)0.0;
    fitParam->R2_adj = (double)0.0;
  }
}

void CLidar_Operations::Fit(double *sig, double *sigMol, int nBins, const char *modeBkg, const char *modeRangesFit, strcFitParam *fitParam, double *sigFit)
{
  fitParam->squared_sum_fit = (double)0.0; // RSS

  if (strcmp(modeBkg, "wB") == 0) 
  {
    double *coeff = (double *)new double[2];
    polyfitCoeff((const double *const)&sigMol[fitParam->indxInitFit], // X DATA
                 (const double *const)&sig[fitParam->indxInitFit],    // Y DATA
                 (unsigned int)fitParam->nFit, (unsigned int)1,
                 (double *)coeff);
    fitParam->m = (double)coeff[1];
    fitParam->b = (double)coeff[0];
    delete[] coeff;

    if (strcmp(modeRangesFit, "all") == 0) 
    {
      for (int i = 0; i < nBins; i++) 
      {
        sigFit[i] = (double)(sigMol[i] * fitParam->m + fitParam->b);
        fitParam->squared_sum_fit = fitParam->squared_sum_fit + pow((sigFit[i] - sig[i]), 2); // RSS
      }
    } 
    else
    {
      for (int i = fitParam->indxInitFit; i <= fitParam->indxEndFit; i++) 
      {
        sigFit[i] = (double)(sigMol[i] * fitParam->m + fitParam->b);
        fitParam->squared_sum_fit = fitParam->squared_sum_fit + pow((sigFit[i] - sig[i]), 2); // RSS
      }
    }
  } 
  else if (strcmp(modeBkg, "wOutB") == 0) 
  {
    double mNum = 0, mDen = 0;
    for (int i = fitParam->indxInitFit; i <= fitParam->indxEndFit; i++) 
    {
      mNum = mNum + sig[i] * sigMol[i];
      mDen = mDen + sigMol[i] * sigMol[i];
    }
    fitParam->m = mNum / mDen;
    fitParam->b = 0;

    if (strcmp(modeRangesFit, "all") == 0) 
    {
      for (int i = 0; i < nBins; i++) 
      {
        sigFit[i] = (double)(sigMol[i] * fitParam->m);
        fitParam->squared_sum_fit = fitParam->squared_sum_fit + pow((sigFit[i] - sig[i]), 2); // RSS
      }
    } 
    else
    {
      for (int i = fitParam->indxInitFit; i <= fitParam->indxEndFit; i++) 
      {
        sigFit[i] = (double)(sigMol[i] * fitParam->m);
        fitParam->squared_sum_fit = fitParam->squared_sum_fit + pow((sigFit[i] - sig[i]), 2); // RSS
      }
    }
  }

  if (fpclassify(fitParam->squared_sum_fit) == FP_NAN) 
  {
    fitParam->var = (double)DBL_MAX;
    fitParam->std = (double)DBL_MAX;
    printf("\n\tFit(): a NAN value was obtained during the fit... "
           "(fitParam->indxInitFit= %d - fitParam->indxEndFit= %d)\n ",
           fitParam->indxInitFit, fitParam->indxEndFit);

    for (int i = 0; i < nBins; i++) {
      if ((fpclassify(sigMol[i]) == FP_NAN) || (fpclassify(sig[i]) == FP_NAN)) {
        printf("\n\t\t sig[%d] = %lf ", i, sig[i]);
        break;
      }
    }
  } 
  else 
  {
    fitParam->var = (double)fitParam->squared_sum_fit / (fitParam->nFit - 1);
    fitParam->std = (double)sqrt(fitParam->var);
  }

  fitParam->mean_sig = (double)0.0;
  fitParam->s = (double)0.0;
  // printf("\n\tFit(): fitParam->indxInitFit = %d \t fitParam->indxEndFit= %d
  // \n", fitParam->indxInitFit , fitParam->indxEndFit ) ;
  sum((double *)sig, (int)fitParam->indxInitFit, (int)fitParam->indxEndFit, (double *)&fitParam->s);

  if (fitParam->s != 0) 
  {
    fitParam->mean_sig = (double)fitParam->s / fitParam->nFit;
    fitParam->squared_sum_sig_vs_Mean = (double)0.0;
    for (int b = fitParam->indxInitFit; b <= fitParam->indxEndFit; b++)
    {
      fitParam->squared_sum_sig_vs_Mean = fitParam->squared_sum_sig_vs_Mean + pow((sig[b] - fitParam->mean_sig), 2); // TSS
    } 

    // R2: COEFFICIENT OF DETERMINATION = 1 - RSS/TSS
    // RSS = Residuals Squared Sum  = ( sig - sigFit   )^2 --> SQUARED SUM OF
    // THE ERROR OF THE MODEL TSS = Total Squares Sum      = ( sig - mean_sig
    // )^2 --> SQUARED SUM OF THE ERROR OF THE MEAN dfTSS = nFit -1 dfRSS = nFit
    // -2 -1 R2_adj = 1 - ( RSS / (nFit -2) ) / ( TSS / (nFit -1) )
    double dfTSS = (double)fitParam->nFit - 1;
    double dfRSS = (double)fitParam->nFit - 2 - 1;
    fitParam->R2 = (double)(fitParam->squared_sum_sig_vs_Mean -
                            fitParam->squared_sum_fit) /
                   fitParam->squared_sum_sig_vs_Mean;
    fitParam->R2_adj =
        (double)1 - ((fitParam->squared_sum_fit / dfRSS) /
                     (fitParam->squared_sum_sig_vs_Mean / dfTSS));
    fitParam->F = (double)(fitParam->squared_sum_sig_vs_Mean -
                           fitParam->squared_sum_fit) /
                  fitParam->squared_sum_fit;
  } else {
    fitParam->R2 = (double)0.0;
    fitParam->F = (double)0.0;
  }
  // printf( "\n Fit() ==> fitParam->squared_sum_sig_vs_Mean= %e \t
  // fitParam->squared_sum_fit= %e \t fitParam->R2= %e \t fitParam->mean_sig= %e
  // \n", 					  fitParam->squared_sum_sig_vs_Mean, fitParam->squared_sum_fit,
  // fitParam->R2, fitParam->mean_sig ) ;
} // void CLidar_Operations::Fit( double *sig, double *sigMol, int nBins, const
  // char *modeBkg, const char *modeRangesFit, strcFitParam *fitParam, double
  // *sigFit )

void CLidar_Operations::TransmissionMethod_pr(double *pr,
                                              strcGlobalParameters *glbParam,
                                              strcMolecularData *dataMol,
                                              int indxBefCloud,
                                              int indxAftCloud, double *VOD) {
  double *prFit = (double *)new double[glbParam->nBins];

  int DELTA_RANGE_LIM_BINS;
  ReadAnalysisParameter((const char *)glbParam->FILE_SOFT_CODED_VALUES,
                        "DELTA_RANGE_LIM_BINS", "int",
                        (int *)&DELTA_RANGE_LIM_BINS);

  strcFitParam fitParam_before_cloud;
  strcFitParam fitParam_after_cloud;
  double prBeforeCloud, prAfterCloud;
  int indxA, indxB;
  do {
    fitParam_before_cloud.indxInitFit = indxBefCloud - (int)round(DELTA_RANGE_LIM_BINS);
    fitParam_before_cloud.indxEndFit = indxBefCloud - (int)round(DELTA_RANGE_LIM_BINS / 5);
    fitParam_before_cloud.nFit = fitParam_before_cloud.indxEndFit - fitParam_before_cloud.indxInitFit + 1;
    Fit((double*)pr, (double*)dataMol->prMol[glbParam->indxCh_to_process], glbParam->nBins, "wB", "NOTall", (strcFitParam *)&fitParam_before_cloud, (double *)prFit);
    indxB = indxBefCloud - (int)round(DELTA_RANGE_LIM_BINS / 2);
    prBeforeCloud = prFit[indxB];
    // printf("\n prFit[indxB]= %lf \t fitParam_before_cloud.m= %lf \n",
    // prFit[indxB], fitParam_before_cloud.m ) ; printf(" pr[%d]= %lf \n",
    // indxB, pr[indxB] ) ;
    fitParam_after_cloud.indxInitFit = indxAftCloud + (int)round(DELTA_RANGE_LIM_BINS / 5);
    fitParam_after_cloud.indxEndFit  = indxAftCloud + (int)round(DELTA_RANGE_LIM_BINS);
    fitParam_after_cloud.nFit = fitParam_after_cloud.indxEndFit - fitParam_after_cloud.indxInitFit + 1;
    Fit((double*)pr, (double*)dataMol->prMol[glbParam->indxCh_to_process], glbParam->nBins, "wB", "NOTall", (strcFitParam *)&fitParam_after_cloud, (double *)prFit);
    indxA = indxAftCloud + (int)round(DELTA_RANGE_LIM_BINS / 2);
    prAfterCloud = prFit[indxA];
    // printf(" prFit[indxA]= %lf \t fitParam_after_cloud.m= %lf \n",
    // prFit[indxA], fitParam_after_cloud.m ) ; printf(" pr[%d]= %lf \n", indxA,
    // pr[indxA] ) ;
    // DELTA_RANGE_LIM_BINS = DELTA_RANGE_LIM_BINS -3 ;
    indxBefCloud = indxBefCloud - 1;
    indxAftCloud = indxAftCloud + 1;
  } while ((prBeforeCloud < prAfterCloud));

  double rPr = prAfterCloud / prBeforeCloud;
  double rPrMol = dataMol->prMol[glbParam->indxCh_to_process][indxA] / dataMol->prMol[glbParam->indxCh_to_process][indxB];
  double rR2 = pow(glbParam->r[indxA], 2) / pow(glbParam->r[indxB], 2);
  double Tp2Cloud = rPr / (rPrMol * rR2);
  // printf("\t\t rPr: %lf - prAfterCloud[%d]: %lf - prBeforeCloud[%d]: %lf \n",
  // rPr, indxA, prAfterCloud, indxB, prBeforeCloud ) ; printf("\t\t %d-%d ---
  // rPr: %lf - rPrMol: %lf - Tp2Cloud: %lf \n", indxBefCloud, indxAftCloud,
  // rPr, rPrMol, Tp2Cloud) ;
  *VOD = -0.5 * log(Tp2Cloud) * cos(dataMol->zenith * PI / 180);
  delete[] prFit;
}

void CLidar_Operations::ODcut(double *prS, strcMolecularData *dataMol,
                              strcGlobalParameters *glbParam,
                              strcFitParam *fitParam, int *clouds_ON) {
  double OD = 0; // CLOUD TRANSMISSION
  // double *pr2	   = (double*) new double [ glbParam->nBins ] ;

  // 	MakeRangeCorrected_array( (double*)prS, (strcGlobalParameters*)glbParam,
  // (strcMolecularData*)dataMol, (double*)pr2 ) ;

  int indxBefCloud, indxAftCloud;
  indxBefCloud = fitParam->indxInitFit;
  indxAftCloud = fitParam->indxEndFit;
  TransmissionMethod_pr((double *)prS, (strcGlobalParameters *)glbParam,
                        (strcMolecularData *)dataMol, (int)indxBefCloud,
                        (int)indxAftCloud, (double *)&OD);

  double OD_cut;
  ReadAnalysisParameter((const char *)glbParam->FILE_PARAMETERS, "OD_cut",
                        "double", (double *)&OD_cut);

  if ((OD >= 0) && (OD <= OD_cut)) {
    printf("\n<%d> filtering cloud due to OD (%lf)...\n", glbParam->evSel, OD);
    for (int i = fitParam->indxEndFit; i <= fitParam->indxEndFit; i++)
      clouds_ON[i] = 0;
  }
  // else
  // 	printf("\nOptical Depth of the cloud: %lf \t Altitude (asl): %lf -
  // %lf\n", OD, glbParam->siteASL + fitParam->indxInitFit * dataMol->dzr,
  // glbParam->siteASL + fitParam->indxEndFit * dataMol->dzr ) ;

  // delete pr2 ;
}

void CLidar_Operations::GetMem_cloudProfiles(strcGlobalParameters *glbParam) {
  cloudProfiles =
      (strcCloudProfiles *)new strcCloudProfiles[glbParam->nEventsAVG];
  for (int e = 0; e < glbParam->nEventsAVG; e++) 
  {
    cloudProfiles[e].clouds_ON = (int *)new int[glbParam->nBins];
    memset(cloudProfiles[e].clouds_ON, 0, (sizeof(int) * glbParam->nBins));
    cloudProfiles[e].indxInitClouds = (int *)new int[NMAXCLOUDS];
    memset(cloudProfiles[e].indxInitClouds, 0, (sizeof(int) * NMAXCLOUDS));
    cloudProfiles[e].indxEndClouds = (int *)new int[NMAXCLOUDS];
    memset(cloudProfiles[e].indxEndClouds, 0, (sizeof(int) * NMAXCLOUDS));
    cloudProfiles[e].VOD_cloud = (double *)new double[NMAXCLOUDS];
    memset(cloudProfiles[e].VOD_cloud, 0, (sizeof(double) * NMAXCLOUDS));
    cloudProfiles[e].test_1 = (double *)new double[glbParam->nBins];
    memset(cloudProfiles[e].test_1, 0, (sizeof(double) * glbParam->nBins));
    cloudProfiles[e].test_2 = (double *)new double[glbParam->nBins];
    memset(cloudProfiles[e].test_2, 0, (sizeof(double) * glbParam->nBins));
    cloudProfiles[e].nClouds = (int)0;

    cloudProfiles[e].indxEndPBL = (int)0;
    cloudProfiles[e].rangeEndPBL = (double)0.0;
  }
}

void CLidar_Operations::GetMem_indxMol(strcGlobalParameters *glbParam) 
{
  indxMol = (strcIndexMol *)new strcIndexMol[glbParam->nEventsAVG];
  for (int e = 0; e < glbParam->nEventsAVG; e++) 
  {
    indxMol[e].indxMolON = (int *)new int[glbParam->nBins];
    memset(indxMol[e].indxMolON, 0, (sizeof(int) * glbParam->nBins));
    indxMol[e].errRMS = (double *)new double[glbParam->nBins];
    memset(indxMol[e].errRMS, 0, (sizeof(double) * glbParam->nBins));
    indxMol[e].indxInicMol = (int *)new int[MAX_MOL_RANGES];
    memset(indxMol[e].indxInicMol, 0, (sizeof(int) * MAX_MOL_RANGES));
    indxMol[e].indxEndMol = (int *)new int[MAX_MOL_RANGES];
    memset(indxMol[e].indxEndMol, 0, (sizeof(int) * MAX_MOL_RANGES));
    indxMol[e].nMolRanges =
        (int)0; // CONTAIN THE NUMBER OF MOLECULAR RANGES DETECTED.
    indxMol[e].indxRef = (int)0;
    indxMol[e].ablHeight = (int)0;
    indxMol[e].endRayFit = (int)0;
  }
}

// void CLidar_Operations::Bias_Residual_Correction( const double *pr,
// strcGlobalParameters *glbParam, strcMolecularData *dataMol, double
// *pr_res_corr )
// {
// 	fitParam.indxInitFit = 300 ;
// 	fitParam.indxEndFit  = 900 ;
// 	fitParam.nFit	  	 = fitParam.indxEndFit - fitParam.indxInitFit +1
// ; 	Fit( (double*)&pr[0], (double*)&dataMol->prMol[0], glbParam->nBins, "wB",
// "all", (strcFitParam*)&fitParam, (double*)dummy ) ;

// 	for (int i =0; i <glbParam->nBins; i++)
// 		pr_res_corr[i] = pr[i] - dummy[i] ;

// 	double *coeff = (double*) new double[2] ;
// 	polyfitCoeff( (const double* const) &sigMol[fitParam->indxInitFit], // X
// DATA 				  (const double* const) &sig[fitParam->indxInitFit], // Y DATA 				  (unsigned
// int       ) fitParam->nFit, 				  (unsigned int		  ) 1, 				  (double*
// ) coeff	 ) ; 	fitParam.m = (double)coeff[1] ; 	fitParam.b =
// (double)coeff[0] ; 	delete coeff ;
// }

/*
//! NO SE USA --> SACAR
void CLidar_Operations::Remove_Cloud_Mol_Range( double *pr, strcGlobalParameters
*glbParam, strcMolecularData *dataMol )
{
                int 	nWinSize = round(
(dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] -
dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] +1)/2 ) ; int
nSteps   = dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] -
dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] +1 - nWinSize   ;

                strcFitParam	fitParam
; double		 	*stdPr 			= (double*) new double
[nSteps] 	; int		 		*indxRef_Start 	= (int*)
new int		[nSteps] 	; int		 		*indxRef_Stop =
(int*) 	new int		[nSteps] 	; double 			*prFit =
(double*) new double[glbParam->nBins] 		; fitParam.indxInitFit =
dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel]	;
                fitParam.indxEndFit  = fitParam.indxInitFit + nWinSize
; fitParam.nFit	  	 = fitParam.indxEndFit - fitParam.indxInitFit +1
; int i 			  	 = 0 ; do
                {
                        Fit( (double*)&pr[0], (double*)&(dataMol->prMol[0]),
fitParam.nFit, "wB", "NOTall", (strcFitParam*)&fitParam, (double*)prFit ) ;
                        stdPr[i] 		 = sqrt(
fitParam.squared_sum_fit/(fitParam.nFit -1) ) ; indxRef_Start[i] =
fitParam.indxInitFit ; indxRef_Stop [i] = fitParam.indxEndFit  ;

                        fitParam.indxInitFit = fitParam.indxInitFit +1
; fitParam.indxEndFit  = fitParam.indxInitFit + nWinSize
; fitParam.nFit	  	 = fitParam.indxEndFit - fitParam.indxInitFit +1
; i++ ; } while( fitParam.indxEndFit <=
dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] ) ; delete[] prFit
;

                int indxMin_Std, minStd ;
                findIndxMin( (double*)stdPr, (int)0, (int)(nSteps -1),
(int*)(&indxMin_Std), (double*)(&minStd) ) ;

                dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel]  =
indxRef_Start[indxMin_Std] ; dataMol->heightRef_Inversion_ASL = (double)
(glbParam->siteASL + glbParam->dzr*(
dataMol->last_Indx_Mol_Low[glbParam->evSel][glbParam->chSel] +
dataMol->last_Indx_Mol_High[glbParam->evSel][glbParam->chSel] )/2) ;
}
*/



    // int a, b;
    // // printf(" --> Getting PBL layer: \n") ;
    // if (cloudProfiles[glbParam->evSel].nClouds == 0) 
    // {
    //   a = (int)round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - glbParam->indxInitSig) * 1/4);
    //   b = (int)round( (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - glbParam->indxInitSig) * 3/8);
    //   // printf(" (1) Fit between the start range and the maximun range (%d,
    //   // %d).", a, b) ;
    // }
    // else if ((cloudProfiles[glbParam->evSel].nClouds >= 1)) 
    // {
    //   for (int c = 0; c < cloudProfiles[glbParam->evSel].nClouds; c++) // SEARCH FOR A CLOUD BASE HIGHER THAN 3 KM
    //   {
    //     if (cloudProfiles[glbParam->evSel].indxInitClouds[c] > (int)round(3000 / glbParam->dr)) 
    //     {
    //       a = (int)round((cloudProfiles[glbParam->evSel].indxInitClouds[c] - round(2000 / glbParam->dr)) * 1 / 4);
    //       b = (int)round((cloudProfiles[glbParam->evSel].indxInitClouds[c] - round(2000 / glbParam->dr)) * 3 / 8);
    //     }
    //   }
    //   if (fitParam.indxInitFit == 10) // IF THE CLOUDS ARE ALL BELOW 3 KM, THE PBL FIT IS DONE AT 3 KM
    //   {
    //     a = (int)-10;
    //     b = (int)-10;
    //     // a = (int)round(
    //     // (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] -
    //     // round(2000/glbParam->dr)) *1/4 ) ; b = (int)round(
    //     // (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] -
    //     // round(2000/glbParam->dr)) *3/8 ) ; printf(" (3) Fit between the start
    //     // range and the maximun range (%d, %d).", a, b) ;
    //   }
    // } // else if ( (cloudProfiles[glbParam->evSel].nClouds >=1) )

    // if (a == -10) 
    // {
    //   fitParam.indxInitFit = (int)round(3000 / glbParam->dr);
    //   fitParam.indxEndFit = fitParam.indxInitFit + (int)deltaNorm;
    // }
    // else
    // {
    //   fitParam.indxInitFit = (int)round(2000 / glbParam->dr + b);
    //   fitParam.indxEndFit = fitParam.indxInitFit + a;

    //   if (fitParam.indxInitFit == fitParam.indxEndFit) 
    //     fitParam.indxEndFit = fitParam.indxInitFit + 1;
    // }
    // fitParam.indxMidFit = (int)round((fitParam.indxInitFit + fitParam.indxEndFit) / 2);
    // fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit + 1;
    // // printf(" --> %f - %f m\n", fitParam.indxInitFit *glbParam->dr,
    // // fitParam.indxEndFit *glbParam->dr ) ;

    // memset((double *)pr_misc, 0, sizeof(double) * glbParam->nBins);
    // RayleighFit((double *)prS, (double *)dataMol->prMol_avg, glbParam->nBins, (strcFitParam *)&fitParam, (double *)pr_misc);

    // for (int i = glbParam->indxInitSig; i < fitParam.indxEndFit; i++) 
    // {
    //   if (prS[i] > (pr_misc[i] + std_ref * std_factor_layer_mask)) 
    //     cloudProfiles[glbParam->evSel].clouds_ON[i] = (int)1;
    //   else
    //     cloudProfiles[glbParam->evSel].clouds_ON[i] = (int)0;
    // }
    // for (int i = 0; i <= glbParam->indxInitSig; i++)
    //   cloudProfiles[glbParam->evSel].clouds_ON[i] = (int)1;

 /*
          // IF THERE ARE CLOUDS DETECTED --> ADJUST THE BOUNDARIES
          int sumLay =0 ;
          sum_int( (int*)&cloudProfiles[glbParam->evSel].clouds_ON[0], (int)0,
     (int)(glbParam->nBins_Ch[glbParam->chSel]-1), (int*)&sumLay ) ; if ( sumLay
     >0 )
          {
                  GetCloudLimits( (strcGlobalParameters*)glbParam ) ; // ONLY
     LIMITS OF THE CLOUDS, *NOT* PBL!!!!

                  for (int c =0; c < cloudProfiles[glbParam->evSel].nClouds;
     c++) {	//! CLOUD *BASE* HEIGH - START
     ////////////////////////////////////////////////////// int 	indxMin
     =0 ; double	min 	=0 ; findIndxMin( (double*)&pr2[0],
     (int)glbParam->indxInitSig,
     (int)cloudProfiles[glbParam->evSel].indxInitClouds[c], (int*)&indxMin,
     (double*)&min ) ;

                          printf("\n BEFORE ADJUSTING CLOUD --> Cloud %d base at
     %f m\n", c+1, cloudProfiles[glbParam->evSel].indxInitClouds[c] *
     glbParam->dr ) ; for (int j =indxMin; j <
     cloudProfiles[glbParam->evSel].indxInitClouds[c] ; j++)
                                  cloudProfiles[glbParam->evSel].clouds_ON[j] =
     (int)1 ; cloudProfiles[glbParam->evSel].indxInitClouds[c] = indxMin ;
                          printf(" AFTER ADJUSTING CLOUD--> Cloud %d base at %f
     m\n", c+1, cloudProfiles[glbParam->evSel].indxInitClouds[c] * glbParam->dr
     ) ;
                          //! CLOUD *BASE* HEIGH - END
     //////////////////////////////////////////////////////

                          //! CLOUD *TOP*  HEIGH - START
     //////////////////////////////////////////////////////
                          // FIT BEFORE THE CLOUD
                          fitParam.indxInitFit =
     cloudProfiles[glbParam->evSel].indxInitClouds[c] - round(deltaNorm*1.5) ;
                          fitParam.indxEndFit  = fitParam.indxInitFit +
     deltaNorm ; fitParam.indxMidFit  = (int)round( (fitParam.indxInitFit +
     fitParam.indxEndFit)/2 ) ; fitParam.nFit	  	 = fitParam.indxEndFit -
     fitParam.indxInitFit +1; memset( (double*)prFit, 0, sizeof(double) *
     glbParam->nBins ) ; RayleighFit( (double*)prS, (double*)dataMol->prMol_avg,
     glbParam->nBins, (strcFitParam*)&fitParam, (double*)prFit ) ;

                          // for (int j =fitParam.indxMidFit ; j <
     glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel]; j++ ) for
     (int j =fitParam.indxMidFit ; j <
     cloudProfiles[glbParam->evSel].indxEndClouds[c] + deltaNorm ; j++ )
                          {
                                  if ( prS[j] < prFit[j] )
                                  {
                                          cloudProfiles[glbParam->evSel].indxEndClouds[c]
     = j ; break ;
                                  }
                          }
                          //! CLOUD *TOP*  HEIGH - END
     ////////////////////////////////////////////////////// } // for (int c =0;
     c < cloudProfiles[glbParam->evSel].nClouds; c++) GetCloudLimits(
     (strcGlobalParameters*)glbParam ) ; } // if ( sumLay >0 ) else // NO CLOUDS
     DETECTED memset( (double*)&cloudProfiles[glbParam->evSel].clouds_ON[0], 0,
     sizeof(int)*glbParam->nBins ) ;
  */
