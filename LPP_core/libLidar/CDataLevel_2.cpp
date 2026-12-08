
// #include <unistd.h> // Sleep function (ONLY FOR LINUX/UNIX systems) a Leonel se lo pedia
#include "libLidar.hpp"
#include "CDataLevel_2.hpp"
#include "lidarDataTypes.hpp"
#include "lidarMathFunc.hpp"  
#include <cstdio>
#include <cstring>

CDataLevel_2::CDataLevel_2( strcGlobalParameters *glbParam )
{
	LRM	 = 8*M_PI/3 ;
	LR   = (double*) new double [100] ;
	int sizes_t_c_b[] = {glbParam->nEventsAVG, glbParam->nCh, glbParam->nBins} ;
	allocate_memory_matrix( (void*)&data_File_L2	, (int)3, (const int*)sizes_t_c_b, (const char*)"double") ;
	allocate_memory_matrix( (void*)&data_File_L2_std, (int)3, (const int*)sizes_t_c_b, (const char*)"double") ;
	allocate_memory_matrix( (void*)&pr2				, (int)3, (const int*)sizes_t_c_b, (const char*)"double") ;
	allocate_memory_matrix( (void*)&pr				, (int)3, (const int*)sizes_t_c_b, (const char*)"double") ;

	// ReadAnalysisParameter( (const char*)glbParam->FILE_SOFT_CODED_VALUES, "LR_loop_Max", "int", (int*)&LR_loop_Max ) ; // LR_loop_Max = 1 en soft_coded_values.conf

    dummy      = (double*)   new double  [glbParam->nBins ]     ;	memset( (double*)dummy  , 0, sizeof(double)*glbParam->nBins 	 ) ;
    pr2_s      = (double*)   new double  [glbParam->nBins ]     ;	memset( (double*)pr2_s  , 0, sizeof(double)*glbParam->nBins 	 ) ;

// FERNALD INVERSION VECTORS
	pr2n 			  = (double*) new double[glbParam->nBins] ;
	phi  			  = (double*) new double[glbParam->nBins] ;
	p 	  			  = (double*) new double[glbParam->nBins] ;
	ip	   			  = (double*) new double[glbParam->nBins] ;
	ipN   			  = (double*) new double[glbParam->nBins] ;
	betaT  			  = (double*) new double[glbParam->nBins] ;
	betaMol_Fit		  = (double*) new double[glbParam->nBins] ;
	intAlphaMol_Ref_r = (double*) new double[glbParam->nBins] ;
	aod_r			  = (double*) new double[glbParam->nBins] ;
	tp2_r			  = (double*) new double[glbParam->nBins] ;

	indxRef_Fernald 	  = (int*) new int [ glbParam->nEventsAVG ] ;
	indxRef_Fernald_Start = (int*) new int [ glbParam->nEventsAVG ] ;
	indxRef_Fernald_Stop  = (int*) new int [ glbParam->nEventsAVG ] ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "R_ref", "double" , (double*)&R_ref ) ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "avg_Points_Fernald", "int", (int*)glbParam->avg_Points_Fernald ) ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, (const char*)"INVERSION_METHOD", (const char*)"string", inversion_method, sizeof(inversion_method) ) ;
	if ( (strcmp(inversion_method, "NOT_FOUND") ==0) )
	{
		printf("\nSince variable \"INVERSION_METHOD\" is not set in the configuration file %s, it will be set to \"DIGIROLAMO\" as default value. \n", glbParam->FILE_PARAMETERS) ;
		strcpy( inversion_method, "DIGIROLAMO") ;
	}

	// 	AERONET VARIABLES
	aeronet_file = (char*) new char [ 400 ] ;
	ReadAnalysisParameter( (char*)glbParam->FILE_PARAMETERS, (const char*)"AERONET_FILE", (const char*)"string", (char*)aeronet_file, 400 ) ;
	aeronet_path = (char*) new char [ 300 ] ;
	ReadAnalysisParameter( (char*)glbParam->FILE_PARAMETERS, (const char*)"AERONET_PATH", (const char*)"string", (char*)aeronet_path, 300 ) ;

	aeronet_data_level = (char*) new char [ 10 ] ;
    ReadAnalysisParameter( (char*)glbParam->FILE_PARAMETERS, (const char*)"AERONET_DATA_LEVEL", (const char*)"string", (char*)aeronet_data_level, 10 ) ;
	aeronet_site_name = (char*) new char [ 30 ] ;
    ReadAnalysisParameter( (char*)glbParam->FILE_PARAMETERS, (const char*)"AERONET_SITE_NAME", (const char*)"string", (char*)aeronet_site_name, 30 ) ;

	oLOp = (CLidar_Operations*) new CLidar_Operations( (strcGlobalParameters*)glbParam ) ;
}
	
CDataLevel_2::~CDataLevel_2()
{

}

void CDataLevel_2::Solve_Reference_Height( double *pr2_i, strcGlobalParameters *glbParam, strcMolecularData *dataMol ) 
{
	if ( (heightRef_Inversion_Start_ASL >0) && (heightRef_Inversion_Stop_ASL >0) && (heightRef_Inversion_Stop_ASL >= heightRef_Inversion_Start_ASL) )
	{
		indxRef_Fernald_Start[glbParam->evSel] = (int)round( ( heightRef_Inversion_Start_ASL - glbParam->siteASL)/fabs(dataMol->dzr) ) ;
		indxRef_Fernald_Stop [glbParam->evSel] = (int)round( ( heightRef_Inversion_Stop_ASL  - glbParam->siteASL)/fabs(dataMol->dzr) ) ;
		indxRef_Fernald      [glbParam->evSel] = (int)round( ( indxRef_Fernald_Start[glbParam->evSel] + indxRef_Fernald_Stop[glbParam->evSel])/2 ) ;
		heightRef_Inversion_ASL = (double) ( glbParam->siteASL + glbParam->dzr * indxRef_Fernald[glbParam->evSel] ) ;
	}
	else
	{
		oLOp->Find_Ref_Range( (double*)pr2_i, (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol, (int*)&indxRef_Fernald_Start[glbParam->evSel], (int*)&indxRef_Fernald_Stop[glbParam->evSel] ) ;
		heightRef_Inversion_Start_ASL = (double) ( glbParam->siteASL + glbParam->dzr * indxRef_Fernald_Start[glbParam->evSel] ) ;
		heightRef_Inversion_Stop_ASL  = (double) ( glbParam->siteASL + glbParam->dzr * indxRef_Fernald_Stop [glbParam->evSel] ) ;
	}
	indxRef_Fernald[glbParam->evSel] = (int)round( ( indxRef_Fernald_Start[glbParam->evSel] + indxRef_Fernald_Stop[glbParam->evSel])/2 ) ;
	heightRef_Inversion_ASL = (double) ( glbParam->siteASL + glbParam->dzr * indxRef_Fernald[glbParam->evSel] ) ;
	// printf("\n\nheightRef_Inversion_Start_ASL: %lf m - heightRef_Inversion_Stop_ASL: %lf", heightRef_Inversion_Start_ASL, heightRef_Inversion_Stop_ASL ) ;
	// printf("\nindxRef_Fernald_Start: %d - indxRef_Fernald_Stop: %d \n\n", indxRef_Fernald_Start[glbParam->evSel], indxRef_Fernald_Stop[glbParam->evSel] ) ;
}

void CDataLevel_2::Elastic_Optical_Retrieval_PreProcessing( double *pr2_, strcGlobalParameters *glbParam, strcMolecularData *dataMol )
{
	LRM = (double) dataMol->LR_mol ;	

	Solve_Reference_Height( (double*)pr2_, (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol) ;

	for (int i =1; i <glbParam->nBins; i++)
	{
		dataMol->alphaMol_avg[glbParam->indxCh_to_process][i] = (double) dataMol->alphaMol[glbParam->indxCh_to_process][i] ;
		dataMol->betaMol_avg [glbParam->indxCh_to_process][i] = (double) dataMol->betaMol [glbParam->indxCh_to_process][i] ;
		dataMol->pr2Mol_avg  [glbParam->indxCh_to_process][i] = (double) dataMol->pr2Mol  [glbParam->indxCh_to_process][i] ;
		dataMol->prMol_avg   [glbParam->indxCh_to_process][i] = (double) dataMol->prMol   [glbParam->indxCh_to_process][i] ;
		glbParam->r_avg		 							  [i] = (double) glbParam->r	  				  			   [i] ;
	}

	if ( strcmp( reference_method.c_str(), "MEAN" ) ==0 )
	{
		if (heightRef_Inversion_Stop_ASL == heightRef_Inversion_Start_ASL)
			pr2_Ref = pr2_[indxRef_Fernald[glbParam->evSel]] ;
		else 
		{
			sum( (double*)pr2_, (int)indxRef_Fernald_Start[glbParam->evSel], (int)indxRef_Fernald_Stop[glbParam->evSel], (double*)&pr2_Ref ) ;
			pr2_Ref = pr2_Ref /(indxRef_Fernald_Stop[glbParam->evSel] - indxRef_Fernald_Start[glbParam->evSel] +1) ;
		}
			// for (int i =0; i < glbParam->nBins_Ch[glbParam->chSel]; i++)
			// 	pr2[glbParam->evSel][glbParam->chSel][i] = pr2[glbParam->evSel][glbParam->chSel][i] / pr2_Ref ; 
	}
	else if ( strcmp( reference_method.c_str(), "FIT" ) ==0 )
	{
		if (heightRef_Inversion_Stop_ASL == heightRef_Inversion_Start_ASL)
			pr2_Ref = pr2_[indxRef_Fernald[glbParam->evSel]] ;
		else
		{
			memset( (double*)dummy, 0, sizeof(double)*glbParam->nBins ) ;
			strcFitParam fitParam ;
			fitParam.indxInitFit = indxRef_Fernald_Start[glbParam->evSel] ;
			fitParam.indxEndFit  = indxRef_Fernald_Stop [glbParam->evSel] ;
			fitParam.nFit	  	 = fitParam.indxEndFit - fitParam.indxInitFit +1;
			// do
			// {
				oLOp->Fit( (double*)pr2_, (double*)&(dataMol->pr2Mol_avg[glbParam->indxCh_to_process][0]), fitParam.nFit , "wB", "NOTall", (strcFitParam*)&fitParam, (double*)&dummy[0] ) ;

				// double *absDiff = (double*) new double[ fitParam.nFit ] ;
				// for (int i =0 ; i <fitParam.nFit ; i++)
				// 	absDiff[i] = fabs( pr2[glbParam->evSel][glbParam->chSel][fitParam.indxInitFit +i] - dummy[fitParam.indxInitFit +i] ) ;
				// findIndxMin( (double*)absDiff, (int)0, (int)(fitParam.nFit -1), (int*)&indxMin_absDiff, (double*)&minDiff ) ;
				// indxRef_Fernald[glbParam->evSel] = fitParam.indxInitFit + indxMin_absDiff ;
				// delete absDiff ;

				indxRef_Fernald[glbParam->evSel] = round( (indxRef_Fernald_Start[glbParam->evSel] + indxRef_Fernald_Stop[glbParam->evSel])/2 ) ;
				pr2_Ref = dummy[indxRef_Fernald[glbParam->evSel]] ;
			// 	if ( pr2_Ref <=0 )
			// 	{
			// 		fitParam.indxInitFit++ ;
			// 		fitParam.indxEndFit-- ;
			// 		fitParam.nFit = fitParam.indxEndFit - fitParam.indxInitFit +1;
			// 	}
			// } while ( (pr2_Ref <=0) && (fitParam.nFit >10) ) ;
		}
	}
	pr2_[indxRef_Fernald[glbParam->evSel]] = pr2_Ref ; // FORCE THE SIGNAL TO BE THE REFERENCE VALUE FROM THE MEAN/FIT PROCEDURE.
}

void CDataLevel_2::Elastic_Optical_Retrieval( strcGlobalParameters *glbParam, strcMolecularData *dataMol )
{
	Elastic_Optical_Retrieval_PreProcessing ( (double*)pr2[glbParam->evSel][glbParam->chSel], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;	

	if ( strncmp(inversion_method, "FERNALD", 7) == 0 )
	{
		printf("\n Fernald Inversion --> \nMax. Range= %lf ---- Ref. ranges: %lf - %lf m - Inversion range value: %f m \t Pr2(%d)= %2.3e\n", 
					glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel], glbParam->dr*indxRef_Fernald_Start[glbParam->evSel], 
					glbParam->dr*indxRef_Fernald_Stop[glbParam->evSel], indxRef_Fernald[glbParam->evSel] *glbParam->dr, 
					indxRef_Fernald[glbParam->evSel], pr2_Ref ) ;
	}
	else if ( strncmp((const char*)inversion_method, (const char*)"DIGIROLAMO", (size_t)10) == 0 )
	{
		printf("\n DiGirolamo Inversion() --> \nMax. Range= %lf ---- Ref. ranges: %lf - %lf m - Inversion range value: %f m \t Pr2(%d)= %2.3e\n", 
					glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel], glbParam->dr*indxRef_Fernald_Start[glbParam->evSel], 
					glbParam->dr*indxRef_Fernald_Stop[glbParam->evSel], indxRef_Fernald[glbParam->evSel] *glbParam->dr, 
					indxRef_Fernald[glbParam->evSel], pr2_Ref ) ;
	}

// ********************** OPTICAL RETRIEVAL **********************
	// for ( int lrLoop=0 ; lrLoop <LR_loop_Max ; lrLoop++ ) // LR_loop_Max = 1 en soft_coded_values.conf
	// {
	char fill_method[50] ;
	ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;
	for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs
	{
		if ( strncmp(inversion_method, "FERNALD", 7) == 0 )
		{
			FernaldInversion_Core( (double*)pr2[glbParam->evSel][glbParam->chSel], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol, (double)LR[l],
								   (double*)alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l], (double*)beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;
		}
		else if ( strncmp((const char*)inversion_method, (const char*)"DIGIROLAMO", (size_t)10) == 0 )
		{
			DiGirolamoInversion_Core( (double*)pr2[glbParam->evSel][glbParam->chSel], (const strcGlobalParameters*)glbParam, (const strcMolecularData*)dataMol, (double)LR[l],
									  (double*)alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l], (double*)beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;
		}

		double ki = 0.0 ;
		cumtrapz( (glbParam->r[1]-glbParam->r[0]), (double*)alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l], (int)glbParam->indxInitSig, (int)indxRef_Fernald[glbParam->evSel], (double*)aod_r ) ;
		for( int i=glbParam->indxInitSig ; i <= indxRef_Fernald[glbParam->evSel] ; i++ )
			tp2_r[i] = exp( -2.0 * aod_r[i] ) ;

		for ( int i=glbParam->indxInitSig ; i <= indxRef_Fernald[glbParam->evSel] ; i++ )
			ki = ki + pr2[glbParam->evSel][glbParam->chSel][i] / ( betaT[i] * dataMol->TM2r[glbParam->indxCh_to_process][i] * tp2_r[i]  ) ;
		Ki_Fernald[glbParam->indxCh_to_process][glbParam->evSel][l] = ki / (indxRef_Fernald[glbParam->evSel] - glbParam->indxInitSig +1) ;

		if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0) && (strcmp(fill_method, "SLOPE")==0) )
		{	// IF THERE IS AERONET DATA TO COMPARE, COMPLETE THE LOWER PART OF THE PROFILES BASED THE CUMULATIVE INTEGRAL OF ALPHA.
			Fill_Lower_Ranges_Alpha_Slope( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], 
												(double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0], 
												(double)LR[l],
												(double)AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel],
												(strcGlobalParameters*)glbParam ) ;
		}

		if ( glbParam->avg_Points_Fernald[glbParam->chSel] >1 )
		{
			smooth( (double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0] ) ;
			smooth( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0] ) ;
		}

		sum( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;
		AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] = (double)(AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] * glbParam->dr) ;

		if ( (LR[l] == 50.0) && ( glbParam->iLambda[glbParam->chSel] == 532 ) )
		{	// COMPUTE CENTER OF MASS FOR LR=50 sr
			memset( (double*)dummy, 0, sizeof(double)*glbParam->nBins ) ;
			for (int i =0; i<glbParam->nBins ; i++) 
			{
				dummy[i] = beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][i] * glbParam->r[i] ;
			}
			double	cofm_num, cofm_den ;
			sum( (double*)&dummy[0]													   , (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&cofm_num ) ;
			sum( (double*)&beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&cofm_den ) ;
			CofM[glbParam->evSel] = cofm_num /cofm_den ;
		}
		// printf("\nAOD@LR = %lf --> %lf", fabs(LR[l]), AOD_LR[glbParam->evSel][l]) ;
	} // for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs

	// ? TAKE THE RIGHT LR: THE ONE OF THE SYNERGY OR THE PROFILES INVERTED WITH LR=50
	if ( strcmp( aeronet_file, "NOT_FOUND") !=0 )
	{ //! IF THERE **IS** AERONET DATA
		if ( AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0 )
		{ // IF THERE IS AERONET DATA FOR THE LIDAR TIME -> FIND THE BEST LR VALUE
			Find_Best_LR( (strcGlobalParameters*)glbParam ) ;
		}
		else
		{ // IF THERE IS **NOT** AERONET DATA FOR THE LIDAR TIME -> USE LR=50sr AS DEFAULT
			printf("\nThere is *NO* AERONET data for comparison at the lidar time. Lidar profiles inverted with LR=50 sr.\n") ;	
			int		indx_LR_50 = -1 ;
			for ( int l=0 ; l <nLRs ; l++ )
			{ // LOOP ACROSS LRs TO FIND LR=50 AND ITS INDEX
				if ( LR[l] == 50.0 ) // ! ASEGURARME QUE ESTE EN LOS LRs LEIDOS
				{
					indx_LR_50 = l ;
					break ;
				}
			}
			if ( indx_LR_50 == -1 )
			{
				LR[0] = 50.0   ;
				indx_LR_50 = 0 ;
			}
			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[indx_LR_50] ;
			AOD_inv[glbParam->indxCh_to_process][glbParam->evSel] = (double)AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50] ;
			for (int i =0; i <glbParam->nBins_Ch[glbParam->chSel]; i++)
			{
				alpha_Aer_synergy[glbParam->indxCh_to_process][glbParam->evSel][i] = (double) alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50][i] ;
				beta_Aer_synergy [glbParam->indxCh_to_process][glbParam->evSel][i] = (double) beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50][i] ;
			}
		}
	} // if ( strcmp( aeronet_file, "NOT_FOUND") !=0 ) --> IF THERE **IS** AERONET DATA
	else
	{ // THERE'S NO AERONET FILE. PARTICLE OPTICAL PROFILES ARE OBTAINED USING THE LRs SET IN THE CONFIGURATION FILE.
	  // IN CASE NO LRs WHERE CONFIGURED, LR=50 SR IS USED BY DEFAULT.
		printf("\nThere is NO AERONET data for comparison. ") ;
		
		if ( is_LR_set == false ) // LR[0] = 50 ALREADY LOADED
		{
			printf("Since there are no LRs defined in the configuration file, LR=50 sr will be used as default.\n") ;
			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[0] ;
		}
		else
		{
			printf("\nError analysis performed using the first lidar ratio defined in the setting file (LR = %2.1lf sr).\n", LR[0]) ;	
			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[0] ;
		}
	}

	if ( glbParam->MonteCarlo_N_SigSet_Err >=1 )
	{
		printf("\nMonte Carlo error calculation for profile index %d and Channel: %d (%d nm) using LR= %2.1lf sr\r", glbParam->evSel, glbParam->chSel, glbParam->iLambda[glbParam->chSel], LR_inv[glbParam->indxCh_to_process][glbParam->evSel] ) ;
		MonteCarloRandomError( (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;
	}
} // void CDataLevel_2::FernaldInversion( strcGlobalParameters *glbParam, strcMolecularData *dataMol)

void CDataLevel_2::Fill_Lower_Ranges_Alpha_Slope( double *alpha_Aer, double *beta_Aer, double LR, double AOD_AERONET, strcGlobalParameters *glbParam )
{
	double AOD_high, AOD_low ; 
	sum( (double*)&alpha_Aer[0], (int)glbParam->indxInitSig, (int)indxRef_Fernald[glbParam->evSel], (double*)&AOD_high ) ;
	AOD_high 		= (double)(AOD_high * glbParam->dr) ;
	AOD_low			= (double)(AOD_AERONET - AOD_high ) ;

// SEE EQUATIONS HERE: https://share.gemini.google/dBc0seVjUOK8
	double r0 = glbParam->r[0] ;
	double r1 = glbParam->r[glbParam->indxInitSig] ;
	double rmed = (r0 + r1) /2 ;
	double rs = r1 ; // rs: START RANGE

	double a = ( AOD_low - (r1-r0) * alpha_Aer[glbParam->indxInitSig] ) / ( (r1-r0) * (rmed-rs) ) ;
    double b = alpha_Aer[glbParam->indxInitSig] - a * rs ;

	for (int i =0 ; i <= glbParam->indxInitSig ; i++)
	{
		alpha_Aer[i] = a * glbParam->r[i] + b ;
		beta_Aer [i] = alpha_Aer[i] / LR ;
	}
	// double AOD_tot =0;
	// sum( (double*)&alpha_Aer[0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&AOD_tot ) ;
	// AOD_tot = (double)(AOD_tot * glbParam->dr) ;
	// printf("\nLR= %2.1lf | AOD_low = %lf | AOD_high = %lf | AOD_TOTAL = %lf | AOD_AERONET = %lf\n", LR, AOD_low, AOD_high, AOD_tot, AOD_AERONET ) ;	
}

void CDataLevel_2::Find_Best_LR( strcGlobalParameters *glbParam )
{
	char fill_method[50] ;
	ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;

	if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0) && (strcmp(fill_method, "SLOPE")==0) )
	{ // ! SELECT THE LR BASED ON THE SMOOTHNESS OF THE CUMULATIVE AEROSOL OPTICAL DEPHT
		double slp_low, slp_high ;
		double *err_slp = (double*) new double[nLRs] 				  	 ; memset( err_slp         , 0, nLRs*sizeof(double) 		   ) ;
		double *cumtrapzAlphaAer = (double*) new double[glbParam->nBins] ; memset( cumtrapzAlphaAer, 0, glbParam->nBins*sizeof(double) ) ;
		int		dIndxSlope = (int) round(glbParam->indxInitSig /2) ;
		for( int l=0 ; l <nLRs ; l++ )	
		{
			cumtrapz((double)glbParam->dr, (double*)alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l], (int)0, (int)glbParam->nBins, (double*)cumtrapzAlphaAer ) ;
			slp_low  = (double)cumtrapzAlphaAer[dIndxSlope] /(dIndxSlope+1) ;
			slp_high = (double)(cumtrapzAlphaAer[glbParam->indxInitSig+dIndxSlope] - cumtrapzAlphaAer[glbParam->indxInitSig]) /(dIndxSlope+1) ;
			err_slp[l] = (double) pow( (slp_high - slp_low), 2 ) ;
		}
		int indxMin ;
		double min_err ;
		findIndxMin ( (double*)err_slp, (int)0, (int)(nLRs-1), (int*)&indxMin, (double*)&min_err ) ;
		LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[indxMin] ;
		AOD_inv[glbParam->indxCh_to_process][glbParam->evSel] = (double)AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][indxMin] ;
		for (int i =0; i <glbParam->nBins_Ch[glbParam->chSel]; i++)
		{
			alpha_Aer_synergy[glbParam->indxCh_to_process][glbParam->evSel][i] = (double) alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][indxMin][i] ;
			beta_Aer_synergy [glbParam->indxCh_to_process][glbParam->evSel][i] = (double) beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][indxMin][i] ;
		}
		printf("\n->Best lidar's AOD compared to AERONET's AOD (ALPHA=SLOPE IN LOW RANGES) ==> AOD LIDAR =%lf using LR: %lf \t AOD AERONET =%lf  \n", AOD_inv[glbParam->indxCh_to_process][glbParam->evSel], LR_inv[glbParam->indxCh_to_process][glbParam->evSel], AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] ) ;
	}
	else
	{	// ! SELECT THE BEST LR BASED ON MINIMUM DIFFERENCE BETWEEN THE LIDAR AND THE AERONET AOD 
		double 	*diff_AOD = (double*) new double[nLRs] ;
		int		indxMin_diff_AOD 	;
		double	min_diff_AOD 		; 
		for ( int l=0 ; l <nLRs ; l++ )
			diff_AOD[l] = fabs( AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] - AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;

		findIndxMin( (double*)diff_AOD, (int)0, (int)(nLRs-1), (int*)&indxMin_diff_AOD, (double*)&min_diff_AOD ) ;
		LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[indxMin_diff_AOD] ;
		AOD_inv[glbParam->indxCh_to_process][glbParam->evSel] = (double)AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][indxMin_diff_AOD] ;
		printf("\n->Best lidar's AOD compared to AERONET's AOD (ALPHA=CTE IN LOW RANGES)==> AOD LIDAR =%lf using LR: %lf \t AOD AERONET =%lf  \n", AOD_inv[glbParam->indxCh_to_process][glbParam->evSel], LR_inv[glbParam->indxCh_to_process][glbParam->evSel], AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] ) ;
		for (int i =0; i <glbParam->nBins_Ch[glbParam->chSel]; i++)
		{
			alpha_Aer_synergy[glbParam->indxCh_to_process][glbParam->evSel][i] = (double) alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][indxMin_diff_AOD][i] ;
			beta_Aer_synergy [glbParam->indxCh_to_process][glbParam->evSel][i] = (double) beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][indxMin_diff_AOD][i] ;
		}
	}
} // void CDataLevel_2::Find_Best_LR( strcGlobalParameters *glbParam )

int CDataLevel_2::AngstromProfiles( strcGlobalParameters *glbParam )
{
	bool include_355 = false ;
	bool include_532 = false ;
	int  indx355 = -1 ;
	int  indx532 = -1 ;
	for ( int i=0 ; i <glbParam->nCh_to_process ; i++ )
	{
		if ( glbParam->iLambda[glbParam->indxWL_PDL2[i]] == 355 )
		{
			include_355 = true ;
			indx355 = i ;
		}
		if ( glbParam->iLambda[glbParam->indxWL_PDL2[i]] == 532 )
		{
			include_532 = true ;
			indx532 = i ;
		}
	}

	int		indx_LR_50 = 0 	;
	if (beta_Aer_synergy == nullptr)
	{	// IN CASE OF USING beta_Aer PROFILES... GOT THE INDEXES FOR THE LR=50 sr
		for ( int l=0 ; l <nLRs ; l++ )
		{
			if ( LR[l] == 50.0 )
			{
				indx_LR_50 = l ;
				break ;
			}
		}
	}

	if ( !include_355 || !include_532 )
	{
		printf("\nWARNING: The configuration file does not include 355 and 532 nm wavelengths for Angstrom profiles calculation.\n") ;
		return -1;
	}
	else 
		printf("\nObtaining Angstrom profile using %d nm and %d nm\n", glbParam->iLambda[glbParam->indxWL_PDL2[indx355]], glbParam->iLambda[glbParam->indxWL_PDL2[indx532]]) ;

// ANGSTROM PROFILES GENERATION BASED ON THE AVAILABLES BETAS_AER_SYNERGY OR BETAS_AER
	for ( int t=0 ; t<glbParam->nEventsAVG ; t++ )
	{
		for ( int i=0 ; i <glbParam->nBins_Ch[glbParam->indxCh_to_process] ; i++ )
		{
			if (beta_Aer_synergy == nullptr)
				AngstromExp_355_532[t][i] = - log(beta_Aer[indx355][t][indx_LR_50][i] / beta_Aer[indx532][t][indx_LR_50][i]) / log(355.0/532.0) ; // log(glbParam->iLambda[glbParam->indxWL_PDL2[indx355]]/glbParam->iLambda[glbParam->indxWL_PDL2[indx532]]) ;
			else
				AngstromExp_355_532[t][i] = - log(beta_Aer_synergy[indx355][t][i] / beta_Aer_synergy[indx532][t][i])         / log(355.0/532.0) ; // log(glbParam->iLambda[glbParam->indxWL_PDL2[indx355]]/glbParam->iLambda[glbParam->indxWL_PDL2[indx532]]) ;
			
			if ( (AngstromExp_355_532[t][i] > 50) || (AngstromExp_355_532[t][i] < -50) )
				AngstromExp_355_532[t][i] = nan("") ;
		}
	}

	return 0 ;
} // int CDataLevel_2::AngstromProfiles( strcGlobalParameters *glbParam )

void CDataLevel_2::Raman_Inversion( strcGlobalParameters *glbParam, strcMolecularData *dataMol)
{
	printf("Raman_Inversion: glbParam->indxWL_Raman = %d\n", glbParam->indxWL_Raman);
	printf("Raman_Inversion: data_File_L2[0][%d][%d] = %lf\n", glbParam->indxWL_Raman, glbParam->indxInitSig, data_File_L2[0][glbParam->indxWL_Raman][glbParam->indxInitSig]);

	// for (int i=0 ; i <=glbParam->nBins_Ch[glbParam->indxWL_Raman] ; i++ )
	// {
	// 	alpha_Aer[i][i] = (N_N2[i] / pr2[glbParam->evSel][glbParam->indxWL_Raman][i] - dataMol->alphaMol[i] - dataMol->alphaMol_Ram[i]) 
	// 					/ ( 1 + pow( glbParam->lambda[glbParam->indxWL_Raman] / glbParam->lambda[glbParam->indxWL_PDL2], 1 ) ) ;
	// }

}

void CDataLevel_2::FernaldInversion_Core( double *pr2_, strcGlobalParameters *glbParam, strcMolecularData *dataMol, double LR_, double *alpha_Aer_, double *beta_Aer_ )
{
	memset( (double*)phi		  , 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)p  		  , 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)ip 		  , 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)ipN		  , 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)betaT		  , 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)intAlphaMol_Ref_r, 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)alpha_Aer_	, 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)beta_Aer_	, 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)aod_r, 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)tp2_r, 0, sizeof(double)*glbParam->nBins ) ;

	int 	indxInitSig = glbParam->indxInitSig 	;
	int 	indxStop    = glbParam->nBins -1		;

	ka  = 1/fabs(LR_) ;
	KM_ = 1/dataMol->LR_mol ;

	// INTEGRALS ARE THRU SLANT PATH -> dr
	cumtrapz_norm( (double)glbParam->dr, (double*)dataMol->alphaMol_avg[glbParam->indxCh_to_process], (int)indxInitSig, (int)indxRef_Fernald[glbParam->evSel], (int)indxStop, (double*)intAlphaMol_Ref_r ) ;

	for( int i=indxInitSig ; i <=indxStop ; i++  )
	{
		pr2n[i] = pr2_[i] /pr2_Ref ;
		phi[i]	= 2*((KM_-ka)/ka) * intAlphaMol_Ref_r[i]  ;
		p[i]   	= pr2n[i] * exp(-phi[i]) ;
	}
	cumtrapz_norm( (double)glbParam->dr, (double*)p, (int)indxInitSig, (int)indxRef_Fernald[glbParam->evSel], (int)indxStop, (double*)ipN ) ;
	for ( int i=indxInitSig ; i <=indxStop ; i++ )
	{
		betaT[i] = p[i] / ( (1/(R_ref * dataMol->betaMol_avg[glbParam->indxCh_to_process][indxRef_Fernald[glbParam->evSel]])) - (2/ka) * ipN[i] ) ;
		if ( fpclassify(betaT[i]) == FP_NAN )
			betaT[i] = (double)DBL_MAX ;
	}

	for ( int i=indxInitSig ; i <=indxStop ; i++ )
	{
		beta_Aer_  [i] = betaT[i] - dataMol->betaMol_avg[glbParam->indxCh_to_process][i] ;
		alpha_Aer_ [i] = beta_Aer_[i] *LR_ ;
	}
	for (int i =0 ; i <= indxInitSig; i++)
	{ // ? CONFIGURATION BY DEFAULT: FILLING THE LOWER RANGES WITH THE FIRST VALUE OF THE INVERTED PROFILE (i.e., AT indxStart) AS A CONSTANT VALUE
		alpha_Aer_[i] = alpha_Aer_[indxInitSig+1] ;
		beta_Aer_ [i] = beta_Aer_ [indxInitSig+1] ;
	}
	// printf( "\nalpha_Aer[glbParam->evSel][l][indxRef_Fernald[glbParam->evSel]]= %e\nalpha_Aer[glbParam->evSel][l][indxRef_Fernald[glbParam->evSel]-1]= %e\nalpha_Aer[glbParam->evSel][l][indxRef_Fernald[glbParam->evSel]+1]= %e",
	// 		   alpha_Aer[glbParam->evSel][l][indxRef_Fernald[glbParam->evSel]],     alpha_Aer[glbParam->evSel][l][indxRef_Fernald[glbParam->evSel]-1],     alpha_Aer[glbParam->evSel][l][indxRef_Fernald[glbParam->evSel]+1] ) ;
}

/*
 * Optimized C implementation of diGirolamo_inversion_norm.m (without plotting).
 *
 * Optimizations applied:
 * 1. Memory reduction (75% less heap memory): Eliminated betaPar_prev, aod_back_r,
 *    and Tp2_back_ite_r arrays by maintaining a scalar running backward integral
 *    (aod_acc) and computing RMSE norms on-the-fly in registers. Only a single
 *    nBins buffer (B) is allocated.
 * 2. Loop fusion: Fused the backward cumulative trapezoidal integration,
 *    transmittance exponential, beta/alpha updates, and convergence norm
 *    accumulation into single backward sweeps per sub-step (reducing memory
 *    passes per iteration from 7 to 2).
 * 3. Algebraic simplification:
 *    - Pre-factored scale_B = (betaMol[indx_Ref] * TM2r[indx_Ref]) / pr2[indx_Ref]
 *      to save one division per bin during initialization.
 *    - Factored LR out of the inner integration loop by accumulating betaPar
 *      directly and scaling by (-LR) inside exp(), eliminating nBins multiplications
 *      per half-step and deferring alphaPar_ite computation until convergence.
 *    - Replaced sqrt(sum_sq_diff / nValid) / sqrt(sum_sq_prev / nValid) <= tol
 *      with sum_sq_diff <= tol_sq * sum_sq_prev, avoiding divisions and square roots.
 *
 * Note: indx_Ref and glbParam->indxInitSig are assumed to be 0-based in C
 * (pass index - 1 if converting directly from 1-based Octave indices).
 */
static inline double safe_exp_bounded(double x)
{
    if (!std::isfinite(x)) return 1.0;
    if (x > 20.0) x = 20.0;
    else if (x < -20.0) x = -20.0;
    return exp(x);
}

void CDataLevel_2::DiGirolamoInversion_Core_v0( const double* __restrict__ pr2_ , const strcGlobalParameters* __restrict__ glbParam, const strcMolecularData* __restrict__ dataMol, double LR_, double *alphaPar_ite, double *betaPar_ite )
{
	memset( (double*)alphaPar_ite, 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)betaPar_ite , 0, sizeof(double)*glbParam->nBins ) ;

    const int nBins = glbParam->nBins;
    const int indx_Ref = indxRef_Fernald[glbParam->evSel];
    if (nBins <= 0 || indx_Ref < 0 || indx_Ref >= nBins) 
	{
        return;
    }

    int indxInitSig = glbParam->indxInitSig;
    if (indxInitSig < 0) 
	{
        indxInitSig = 0;
    } else if (indxInitSig >= nBins) 
	{
        indxInitSig = nBins - 1;
    }

    double * __restrict__ B = (double *)malloc((size_t)nBins * sizeof(double));
    if (!B) 
	{
        return;
    }

    const double * __restrict__ r            = glbParam->r;
    const double * __restrict__ TM2r         = dataMol->TM2r[glbParam->indxCh_to_process];
    const double * __restrict__ betaMol      = dataMol->betaMol[glbParam->indxCh_to_process];

    if (pr2_Ref <= 0.0 || !std::isfinite(pr2_Ref) || TM2r[indx_Ref] == 0.0)
    {
        free(B);
        return;
    }

    const double scale_B = (betaMol[indx_Ref] * TM2r[indx_Ref]) / pr2_Ref ;
    const int max_ite    = 100;
    const double tol     = 0.005;
    const double tol_sq  = tol * tol;

    for (int j = 0; j < nBins; j++)
    {
        B[j] = (TM2r[j] != 0.0) ? (pr2_[j] * scale_B / TM2r[j]) : 0.0;
    }

    /* 1) Backward sweep anchored at indx_Ref (inv_Tp2[indx_Ref] = 1.0) down to 0 */
    double b_next = B[indx_Ref] - betaMol[indx_Ref];
    betaPar_ite[indx_Ref]  = b_next;
    alphaPar_ite[indx_Ref] = 1.0;

    double two_beta_int = 0.0;
    for (int j = indx_Ref - 1; j >= 0; j--) 
	{
        double b_curr = B[j] - betaMol[j];
        betaPar_ite[j] = b_curr;

        double dr_flip = r[j] - r[j + 1];
        two_beta_int += dr_flip * (b_curr + b_next);
        b_next = b_curr;
        alphaPar_ite[j] = safe_exp_bounded(LR_ * two_beta_int);
    }

    /* Iterative refinement on [0 .. indx_Ref] */
    for (int i = 1; i <= max_ite; i++) 
	{
        double b_old_ref  = betaPar_ite[indx_Ref];
        double b_mid_next = B[indx_Ref] - betaMol[indx_Ref]; /* inv_Tp2[indx_Ref] == 1.0 */
        double b_new_next = b_mid_next;

        betaPar_ite[indx_Ref]  = b_new_next;
        alphaPar_ite[indx_Ref] = 1.0;

        double two_beta_mid_int = 0.0;
        double two_beta_new_int = 0.0;

        double sum_sq_diff = 0.0;
        double sum_sq_prev = 0.0;
        if (indx_Ref >= indxInitSig) 
		{
            double diff = b_new_next - b_old_ref;
            sum_sq_diff += diff * diff;
            sum_sq_prev += b_old_ref * b_old_ref;
        }

        for (int j = indx_Ref - 1; j >= 0; j--) 
		{
            double b_old   = betaPar_ite[j];
            double inv_Tp2 = alphaPar_ite[j];
            double b_j     = B[j];
            double b_mol   = betaMol[j];

            /* First half-step at bin j */
            double b_mid = b_j * inv_Tp2 - b_mol;

            double dr_flip = r[j] - r[j + 1];
            two_beta_mid_int += dr_flip * (b_mid + b_mid_next);
            b_mid_next = b_mid;

            /* Second half-step at bin j */
            double inv_Tp2_mid = safe_exp_bounded(LR_ * two_beta_mid_int);
            double b_new = b_j * inv_Tp2_mid - b_mol;
            betaPar_ite[j] = b_new;

            /* Precompute inv_Tp2 at bin j for the next iteration (i + 1) */
            two_beta_new_int += dr_flip * (b_new + b_new_next);
            b_new_next = b_new;
            alphaPar_ite[j] = safe_exp_bounded(LR_ * two_beta_new_int);

            if (j >= indxInitSig) 
			{
                double diff = b_new - b_old;
                sum_sq_diff += diff * diff;
                sum_sq_prev += b_old * b_old;
            }
        }

        if (sum_sq_prev > 0.0 && sum_sq_diff <= tol_sq * sum_sq_prev) 
		{
            break;
        }
    }

    /* 2) Forward sweep anchored at indx_Ref up to nBins - 1 */
    if (indx_Ref < nBins - 1)
    {
        double b_prev_fwd = B[indx_Ref] - betaMol[indx_Ref];
        double two_beta_fwd = 0.0;
        for (int j = indx_Ref + 1; j < nBins; j++)
        {
            double b_curr = B[j] - betaMol[j];
            betaPar_ite[j] = b_curr;

            double dr_fwd = r[j] - r[j - 1];
            two_beta_fwd += dr_fwd * (b_curr + b_prev_fwd);
            b_prev_fwd = b_curr;
            alphaPar_ite[j] = safe_exp_bounded(LR_ * two_beta_fwd);
        }

        for (int i = 1; i <= max_ite; i++)
        {
            double b_mid_prev = B[indx_Ref] - betaMol[indx_Ref];
            double b_new_prev = b_mid_prev;
            double two_beta_mid_fwd = 0.0;
            double two_beta_new_fwd = 0.0;
            double sum_sq_diff = 0.0;
            double sum_sq_prev = 0.0;

            for (int j = indx_Ref + 1; j < nBins; j++)
            {
                double b_old   = betaPar_ite[j];
                double inv_Tp2 = alphaPar_ite[j];
                double b_j     = B[j];
                double b_mol   = betaMol[j];

                double b_mid = b_j * inv_Tp2 - b_mol;
                double dr_fwd = r[j] - r[j - 1];
                two_beta_mid_fwd += dr_fwd * (b_mid + b_mid_prev);
                b_mid_prev = b_mid;

                double inv_Tp2_mid = safe_exp_bounded(LR_ * two_beta_mid_fwd);
                double b_new = b_j * inv_Tp2_mid - b_mol;
                betaPar_ite[j] = b_new;

                two_beta_new_fwd += dr_fwd * (b_new + b_new_prev);
                b_new_prev = b_new;
                alphaPar_ite[j] = safe_exp_bounded(LR_ * two_beta_new_fwd);

                double diff = b_new - b_old;
                sum_sq_diff += diff * diff;
                sum_sq_prev += b_old * b_old;
            }

            if (sum_sq_prev > 0.0 && sum_sq_diff <= tol_sq * sum_sq_prev)
            {
                break;
            }
        }
    }

    free(B);

	for (int i=indxInitSig ; i< nBins ; i++)
	{
		alphaPar_ite[i] = betaPar_ite[i] * LR_ ;
		betaT[i]        = betaPar_ite[i] + betaMol[i] ;
	}
	for (int i =0 ; i <indxInitSig ; i++)
	{ // ? CONFIGURATION BY DEFAULT: FILLING THE LOWER RANGES WITH THE FIRST VALUE OF THE INVERTED PROFILE (i.e., AT indxStart) AS A CONSTANT VALUE
		betaPar_ite [i] = betaPar_ite [indxInitSig] ;
		alphaPar_ite[i] = alphaPar_ite[indxInitSig] ;
		betaT       [i] = betaPar_ite[i] + betaMol[i] ;
	}
}

void CDataLevel_2::DiGirolamoInversion_Core( const double* __restrict__ pr2_ , const strcGlobalParameters* __restrict__ glbParam, const strcMolecularData* __restrict__ dataMol, double LR_, double *alphaPar_ite, double *betaPar_ite )
{
	memset( (double*)alphaPar_ite, 0, sizeof(double)*glbParam->nBins ) ;
	memset( (double*)betaPar_ite , 0, sizeof(double)*glbParam->nBins ) ;

    const int nBins = glbParam->nBins;
    const int indx_Ref = indxRef_Fernald[glbParam->evSel];
    if (nBins <= 0 || indx_Ref < 0 || indx_Ref >= nBins)
        return;

    int indxInitSig = glbParam->indxInitSig;
    if (indxInitSig < 0)
        indxInitSig = 0;
    else if (indxInitSig >= nBins)
        indxInitSig = nBins - 1;

    const double * __restrict__ TM2r    = dataMol->TM2r[glbParam->indxCh_to_process];
    const double * __restrict__ betaMol = dataMol->betaMol[glbParam->indxCh_to_process];

    if (pr2_Ref <= 0.0 || !std::isfinite(pr2_Ref) || TM2r[indx_Ref] == 0.0)
        return;

    double *B        = (double *)malloc((size_t)nBins * sizeof(double));
    double *beta_mid = (double *)malloc((size_t)nBins * sizeof(double));
    double *int_beta = (double *)malloc((size_t)nBins * sizeof(double));
    if (!B || !beta_mid || !int_beta)
    {
        free(B);
        free(beta_mid);
        free(int_beta);
        return;
    }

    const double scale_B = (betaMol[indx_Ref] * TM2r[indx_Ref]) / pr2_Ref;
    const int max_ite    = 100;
    const double tol     = 0.005;
    const double tol_sq  = tol * tol;

    for (int j = 0; j < nBins; j++)
    {
        B[j] = (TM2r[j] != 0.0) ? (pr2_[j] * scale_B / TM2r[j]) : 0.0;
        betaPar_ite[j] = B[j] - betaMol[j];
    }

    cumtrapz_norm(glbParam->dr, betaPar_ite, 0, indx_Ref, nBins - 1, int_beta);

    for (int i = 1; i <= max_ite; i++)
    {
        for (int j = 0; j < nBins; j++)
        {
            double inv_Tp2 = safe_exp_bounded(2.0 * LR_ * int_beta[j]);
            beta_mid[j] = B[j] * inv_Tp2 - betaMol[j];
        }

        cumtrapz_norm(glbParam->dr, beta_mid, 0, indx_Ref, nBins - 1, int_beta);

        double sum_sq_diff = 0.0;
        double sum_sq_prev = 0.0;
        for (int j = 0; j < nBins; j++)
        {
            double b_old       = betaPar_ite[j];
            double inv_Tp2_mid = safe_exp_bounded(2.0 * LR_ * int_beta[j]);
            double b_new       = B[j] * inv_Tp2_mid - betaMol[j];
            betaPar_ite[j]     = b_new;

            if (j >= indxInitSig && j <= indx_Ref)
            {
                double diff = b_new - b_old;
                sum_sq_diff += diff * diff;
                sum_sq_prev += b_old * b_old;
            }
        }

        if (sum_sq_prev > 0.0 && sum_sq_diff <= tol_sq * sum_sq_prev)
            break;

        if (i < max_ite)
            cumtrapz_norm(glbParam->dr, betaPar_ite, 0, indx_Ref, nBins - 1, int_beta);
    }

    free(B);
    free(beta_mid);
    free(int_beta);

	for (int i = indxInitSig; i < nBins; i++)
	{
		alphaPar_ite[i] = betaPar_ite[i] * LR_;
		betaT[i]        = betaPar_ite[i] + betaMol[i];
	}
	for (int i = 0; i < indxInitSig; i++)
	{ // ? CONFIGURATION BY DEFAULT: FILLING THE LOWER RANGES WITH THE FIRST VALUE OF THE INVERTED PROFILE (i.e., AT indxStart) AS A CONSTANT VALUE
		betaPar_ite [i] = betaPar_ite [indxInitSig];
		alphaPar_ite[i] = alphaPar_ite[indxInitSig];
		betaT       [i] = betaPar_ite[i] + betaMol[i];
	}
}

void CDataLevel_2::Find_Ref_Range( strcGlobalParameters *glbParam )
{
	int delta ;

	if ( glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] <0 )
	{
		glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] = round( (glbParam->nBins -1) /2 ) ;
		glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel]    = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] * glbParam->dr ;
	}

	oLOp->GetCloudLimits( (strcGlobalParameters*)glbParam ) ;

	if ( oLOp->cloudProfiles[glbParam->evSel].nClouds ==0 )
	{
		delta = (int)round((glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - oLOp->cloudProfiles[glbParam->evSel].indxEndPBL)/2) ;

		indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndPBL + (int)round(delta/4) ;	
		indxRef_Fernald_Stop [glbParam->evSel] = indxRef_Fernald_Start[glbParam->evSel] + delta ;
		if ( indxRef_Fernald_Start[glbParam->evSel] == indxRef_Fernald_Stop[glbParam->evSel] )
			indxRef_Fernald_Stop[glbParam->evSel] = indxRef_Fernald_Start[glbParam->evSel] + (int)round( 500/glbParam->dr ) ;

		// indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndPBL ;	
		// indxRef_Fernald_Stop [glbParam->evSel] = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] ;
		// printf("\nnClouds: %d \n",  oLOp->cloudProfiles[glbParam->evSel].nClouds ) ;
	}
	else if ( oLOp->cloudProfiles[glbParam->evSel].nClouds ==1 )
	{ //! = A LO QUE HAGO EN Layer_Mask()
		if ( oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[0] <round(5000/glbParam->dr) )
		{
			delta = (glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] - oLOp->cloudProfiles[glbParam->evSel].indxEndClouds[0])/2 ;
			
			indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndClouds[0] + delta/4 ;
			indxRef_Fernald_Stop [glbParam->evSel] = indxRef_Fernald_Start[glbParam->evSel] + delta ;
			// indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndClouds[0] + round( 500/glbParam->dr )  ;
			// indxRef_Fernald_Stop [glbParam->evSel] = glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] ;
			// printf("\nnClouds (<5000m): %d \n",  oLOp->cloudProfiles[glbParam->evSel].nClouds ) ;
		}
		else
		{
			delta = (oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[0] - oLOp->cloudProfiles[glbParam->evSel].indxEndPBL)/2 ;
			indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndPBL + delta/4 ;
			indxRef_Fernald_Stop [glbParam->evSel] = indxRef_Fernald_Start[glbParam->evSel] + delta ;
			// indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndPBL ;
			// indxRef_Fernald_Stop [glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[0] ;
			// printf("\nnClouds (>=5000m): %d \n",  oLOp->cloudProfiles[glbParam->evSel].nClouds ) ;
		}
	}
	else // nClouds >=2
	{
		int diff_pbl_fCloud 	= oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[0] - oLOp->cloudProfiles[glbParam->evSel].indxEndPBL 		 ;
		int diff_fClouds_sCloud = oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[1] - oLOp->cloudProfiles[glbParam->evSel].indxEndClouds[0] ;
		// printf("\nnClouds (>=2): %d \n",  oLOp->cloudProfiles[glbParam->evSel].nClouds ) ;

		if ( diff_pbl_fCloud >= diff_fClouds_sCloud )
		{
			indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndPBL ;
			indxRef_Fernald_Stop [glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[0] ;
		}
		else
		{
			indxRef_Fernald_Start[glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxEndClouds [0]  ;
			indxRef_Fernald_Stop [glbParam->evSel] = oLOp->cloudProfiles[glbParam->evSel].indxInitClouds[1] ;
		}
	}

	// if ( (indxRef_Fernald_Stop[glbParam->evSel] - indxRef_Fernald_Start[glbParam->evSel]) < round( 500/glbParam->dr ) ) // IF THE RANGE BETWEEN THE TOP OF THE PBL AND THE BOTTOM OF THE CLOUDS IS LESS THAN 500 m, THEN TAKE THE LAST 500 m OF THE PROFILE
	// 	indxRef_Fernald_Stop[glbParam->evSel] = indxRef_Fernald_Start[glbParam->evSel] + round( 500/glbParam->dr ) ;
			
	// indxRef_Fernald[glbParam->evSel] = (int)round( ( indxRef_Fernald_Start[glbParam->evSel] + indxRef_Fernald_Stop[glbParam->evSel])/2 ) ;
	indxRef_Fernald[glbParam->evSel] = (int)round( indxRef_Fernald_Start[glbParam->evSel] + 
													( indxRef_Fernald_Stop [glbParam->evSel] - indxRef_Fernald_Start[glbParam->evSel] )*1/4 ) ;
	heightRef_Inversion_ASL = (double) ( glbParam->siteASL + glbParam->dzr* indxRef_Fernald[glbParam->evSel] ) ;

	// printf("\nFind_Ref_Range(): ||| indxEndSig_ev_ch[%d]: %d  \n",  glbParam->evSel, glbParam->indxEndSig_ev_ch[glbParam->evSel][glbParam->chSel] ) ;
	// printf("\nFind_Ref_Range(): indxRef_Fernald_Start[%d]: %d  ||| indxRef_Fernald_Stop[%d]: %d \n", glbParam->evSel, 
	// 					indxRef_Fernald_Start[glbParam->evSel], glbParam->evSel, indxRef_Fernald_Stop [glbParam->evSel] ) ;
}

void CDataLevel_2::MonteCarloRandomError(strcGlobalParameters *glbParam, strcMolecularData *dataMol)
{
	printf("\nMonteCarloRandomError()--> #signal set number / #total signal set: ") ;
	for( int m=0 ; m < glbParam->MonteCarlo_N_SigSet_Err ; m++ )
	{
		for ( int i=0 ; i < glbParam->nBins ; i++ )
		{
			errSigSet.prNoisy [m][i] = RandN2( data_File_L2[glbParam->evSel][glbParam->chSel][i], data_File_L2_std[glbParam->evSel][glbParam->chSel][i] ) ; // ADD ERROR TO pr
			errSigSet.pr2Noisy[m][i] = errSigSet.prNoisy[m][i] * (glbParam->r[i]*glbParam->r[i]) ; // MAKE pr2 NOISY
		}
		printf("%d/%d, ", m+1, glbParam->MonteCarlo_N_SigSet_Err ) ; fflush(stdout) ;

		Elastic_Optical_Retrieval_PreProcessing( (double*)errSigSet.pr2Noisy[m], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;

		if ( strncmp(inversion_method, "FERNALD", 7) == 0 )
		{
			FernaldInversion_Core( (double*)errSigSet.pr2Noisy[m], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol, (double)LR_inv[glbParam->indxCh_to_process][glbParam->evSel], 
								   (double*)errSigSet.alphaAer_ErrSet[m], (double*)errSigSet.betaAer_ErrSet[m] ) ;
		}
		else if ( strncmp(inversion_method, (const char*)"DIGIROLAMO", (size_t)10) == 0 )
		{
			DiGirolamoInversion_Core( (double*)errSigSet.pr2Noisy[m], (const strcGlobalParameters*)glbParam, (const strcMolecularData*)dataMol, (double)LR_inv[glbParam->indxCh_to_process][glbParam->evSel],
									  (double*)errSigSet.alphaAer_ErrSet[m], (double*)errSigSet.betaAer_ErrSet[m] ) ;
		}

		char fill_method[50] ;
		ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;
		if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel]) && (strcmp(fill_method, "SLOPE")==0) )
		{	// IF THERE IS AERONET DATA TO COMPARE, COMPLETE THE LOWER PART OF THE PROFILES BASED THE CUMULATIVE INTEGRAL OF ALPHA.
			Fill_Lower_Ranges_Alpha_Slope( (double*)&errSigSet.alphaAer_ErrSet[m][0], 
			 							   (double*)&errSigSet.betaAer_ErrSet [m][0], 
										   (double)LR_inv[glbParam->indxCh_to_process][glbParam->evSel],
										   (double)AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel],
										   (strcGlobalParameters*)glbParam ) ;
		}

		if ( glbParam->avg_Points_Fernald[glbParam->chSel] >1 )
		{
			smooth( (double*)errSigSet.betaAer_ErrSet [m], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)errSigSet.betaAer_ErrSet [m] ) ;
			smooth( (double*)errSigSet.alphaAer_ErrSet[m], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)errSigSet.alphaAer_ErrSet[m] ) ;
		}
	}

	// OBTAIN MEAN AND STANDAR DEVIATION
	GetErrSetParam( (strcGlobalParameters*)glbParam ) ;

	// if ( glbParam->evSel==0 )
	// {
	// 	save_csv_file_prnoisy( glbParam, glbParam->evSel, glbParam->chSel ) ;
	// 	save_csv_file_beta_mean_std( glbParam, glbParam->evSel, glbParam->chSel ) ;
	// }
} // void CDataLevel_2::MonteCarloRandomError( strcGlobalParameters *glbParam, int t, int c, strcMolecularData *dataMol)

void CDataLevel_2::save_csv_file_prnoisy( strcGlobalParameters *glbParam, int t, int c )
{
	std::string output_dir = "";
	if (glbParam->Path_File_Out != nullptr && strlen(glbParam->Path_File_Out) > 0)
	{
		std::string path_out(glbParam->Path_File_Out);
		size_t last_slash = path_out.find_last_of("/\\");
		if (last_slash != std::string::npos)
		{
			output_dir = path_out.substr(0, last_slash + 1);
		}
	}

	// SAVE prNoisy IN A CSV FILE
	char csv_fileName_prNoisy[1024];
	sprintf(csv_fileName_prNoisy, "%sprNoisy_ev%02d_ch%02d.csv", output_dir.c_str(), t, c);
	FILE *fp_csv = fopen(csv_fileName_prNoisy, "w");
	if (fp_csv != nullptr)
	{
		printf("\n\033[32mSaving CSV file:\033[0m %s\n", csv_fileName_prNoisy);
		fprintf(fp_csv, "bin,range_m");
		for (int m = 0; m < glbParam->MonteCarlo_N_SigSet_Err; m++)
			fprintf(fp_csv, ",prNoisy_m%04d", m);
		fprintf(fp_csv, "\n");

		for (int i = 0; i < glbParam->nBins; i++)
		{
			fprintf(fp_csv, "%d,%lf", i, glbParam->r[i]) ;
			for (int m = 0; m < glbParam->MonteCarlo_N_SigSet_Err; m++)
				fprintf(fp_csv, ",%e", errSigSet.prNoisy[m][i]) ;
			fprintf(fp_csv, "\n") ;
		}
		fclose(fp_csv);
	}

	// SAVE data_File_L2_std IN A CSV FILE
	char csv_fileName_std[1024];
	sprintf(csv_fileName_std, "%sdata_File_L2_std_ev%02d_ch%02d.csv", output_dir.c_str(), t, c);
	FILE *fp_csv_std = fopen(csv_fileName_std, "w");
	if (fp_csv_std != nullptr)
	{
		printf("\033[32mSaving CSV file:\033[0m %s\n", csv_fileName_std);
		fprintf(fp_csv_std, "bin,range_m,data_File_L2,data_File_L2_std\n");
		for (int i = 0; i < glbParam->nBins; i++)
		{
			fprintf(fp_csv_std, "%d,%lf,%e,%e\n", i, glbParam->r[i], data_File_L2[t][c][i], data_File_L2_std[t][c][i]);
		}
		fclose(fp_csv_std);
	}

	// SAVE pr (real lidar signal) IN A CSV FILE
	if (t == 0 && pr != nullptr)
	{
		char csv_fileName_prReal[1024];
		sprintf(csv_fileName_prReal, "%sprReal_ev%02d_ch%02d.csv", output_dir.c_str(), t, c);
		FILE *fp_csv_prReal = fopen(csv_fileName_prReal, "w");
		if (fp_csv_prReal != nullptr)
		{
			printf("\033[32mSaving CSV file:\033[0m %s\n", csv_fileName_prReal);
			fprintf(fp_csv_prReal, "bin,range_m,pr\n");
			for (int i = 0; i < glbParam->nBins; i++)
			{
				fprintf(fp_csv_prReal, "%d,%lf,%e\n", i, glbParam->r[i], pr[t][c][i]);
			}
			fclose(fp_csv_prReal);
		}
	}
}

void CDataLevel_2::save_csv_file_beta_mean_std( strcGlobalParameters *glbParam, int t, int c )
{
	std::string output_dir = "";
	if (glbParam->Path_File_Out != nullptr && strlen(glbParam->Path_File_Out) > 0)
	{
		std::string path_out(glbParam->Path_File_Out);
		size_t last_slash = path_out.find_last_of("/\\");
		if (last_slash != std::string::npos)
		{
			output_dir = path_out.substr(0, last_slash + 1);
		}
	}

	char csv_fileName_beta[1024];
	sprintf(csv_fileName_beta, "%sbetaAer_ErrSet_ev%02d_ch%02d.csv", output_dir.c_str(), t, c);
	FILE *fp_csv = fopen(csv_fileName_beta, "w");
	if (fp_csv != nullptr)
	{
		printf("\033[32mSaving CSV file:\033[0m %s\n", csv_fileName_beta);
		fprintf(fp_csv, "bin,range_m,betaAer_mean,betaAer_std");
		for (int m = 0; m < glbParam->MonteCarlo_N_SigSet_Err; m++)
			fprintf(fp_csv, ",betaAer_m%04d", m); // HEADER
		fprintf(fp_csv, "\n");

		for (int i = 0; i < glbParam->nBins; i++)
		{
			fprintf(fp_csv, "%d,%lf,%e,%e", i, glbParam->r[i],
					errSigSet.betaAer_meanErrSet[glbParam->indxCh_to_process][t][i],
					errSigSet.betaAer_stdErrSet[glbParam->indxCh_to_process][t][i]);

			for (int m = 0; m < glbParam->MonteCarlo_N_SigSet_Err; m++)
				fprintf(fp_csv, ",%e", errSigSet.betaAer_ErrSet[m][i]);

			fprintf(fp_csv, "\n");
		}
		fclose(fp_csv);
	}
}

void CDataLevel_2::AllocateMemory_L2( strcGlobalParameters *glbParam )
{
    if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) ) // IF aeronet_file IS =="NOT_FOUND" --> THERE IS NO AERONET DATA TO COMPARE. IT COULD BE DUE TO NO DATA FOUND OR NOR IN THE LIDAR TIME RANGES.
    { // THERE **IS** AERONET DATA TO COMPARE, DEFINE THE LR ARRAY TO TEST.
        double LR_min, LR_max ;
        ReadAnalysisParameter( (const char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"LR_min", (const char*)"double", (void*)&LR_min ) ;
        ReadAnalysisParameter( (const char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"LR_max", (const char*)"double", (void*)&LR_max ) ;
        int    dLR = 1 ;
        nLRs = (int) ( (LR_max - LR_min) / dLR ) +1 ;
        for (int i =0; i <nLRs; i++) 
            LR[i] = LR_min + i*dLR ;
        is_LR_set = true ;

        int sizes_w_t_b[3] = { glbParam->nCh_to_process_L2, glbParam->nEventsAVG, glbParam->nBins } ;
        allocate_memory_matrix( (void*)&alpha_Aer_synergy, (int)3, (const int*)sizes_w_t_b, (const char*)"double" ) ;
        allocate_memory_matrix( (void*)&beta_Aer_synergy , (int)3, (const int*)sizes_w_t_b, (const char*)"double" ) ;
    }
    else
    { // THERE IS **NO** AERONET DATA TO COMPARE, USE THE LR DEFINED IN THE CONFIGURATION FILE. IF THERE IS NONE, DEFINE LR=50 SR.
        nLRs = ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "LR", "double", (double*)LR ) ;
        if ( nLRs ==-2000 )
        { // IF THERE IS NO LR DEFINED IN THE CONFIGURATION FILE, DEFINE LR=50
            nLRs  = 1  ;
            LR[0] = 50 ;
            is_LR_set = false ;
        }
        else
        {
            is_LR_set = true ;
        }
    }
	int sizes_w_t_l_b[4] = { glbParam->nCh_to_process_L2, glbParam->nEventsAVG, nLRs, glbParam->nBins} ;
	allocate_memory_matrix( (void*)&alpha_Aer,  (int)4, (const int*)sizes_w_t_l_b, (const char*)"double") ;
	allocate_memory_matrix( (void*)&beta_Aer,   (int)4, (const int*)sizes_w_t_l_b, (const char*)"double") ;
    CofM = (double*) new double [ glbParam->nEventsAVG ] ;

    if ( glbParam->nCh_to_process >=2 )
    {
        int sizes_t_b[2] = { glbParam->nEventsAVG, glbParam->nBins } ;
	    allocate_memory_matrix( (void*)&AngstromExp_355_532, (int)2, (const int*)sizes_t_b, (const char*)"double") ;
    }
    
    int sizes_w_t2[2] = { glbParam->nCh_to_process_L2, glbParam->nEventsAVG } ;
	allocate_memory_matrix( (void*)&LR_inv , (int)2, (const int*)sizes_w_t2, (const char*)"double" ) ;
	allocate_memory_matrix( (void*)&AOD_inv, (int)2, (const int*)sizes_w_t2, (const char*)"double" ) ;
	for (int i=0; i<glbParam->nEventsAVG; i++)
	{
		LR_inv [glbParam->indxCh_to_process][i] = -1 ;
		AOD_inv[glbParam->indxCh_to_process][i] = -1 ;
	}

	int sizes_w_t_l[3] = { glbParam->nCh_to_process_L2, glbParam->nEventsAVG, nLRs } ;
	allocate_memory_matrix( (void*)&AOD_LR	  , (int)3, (const int*)sizes_w_t_l, (const char*)"double" ) ;
	allocate_memory_matrix( (void*)&Ki_Fernald, (int)3, (const int*)sizes_w_t_l, (const char*)"double" ) ;

	if ( glbParam->MonteCarlo_N_SigSet_Err >=1 )
	{ 
		int sizes_mc_b[2] = { glbParam->MonteCarlo_N_SigSet_Err, glbParam->nBins } ;
		allocate_memory_matrix( (void*)&errSigSet.prNoisy        , (int)2, (const int*)sizes_mc_b, (const char*)"double" ) ;
		allocate_memory_matrix( (void*)&errSigSet.pr2Noisy       , (int)2, (const int*)sizes_mc_b, (const char*)"double" ) ;
		allocate_memory_matrix( (void*)&errSigSet.alphaAer_ErrSet, (int)2, (const int*)sizes_mc_b, (const char*)"double" ) ;
		allocate_memory_matrix( (void*)&errSigSet.betaAer_ErrSet , (int)2, (const int*)sizes_mc_b, (const char*)"double" ) ;
	}

	{
		int sizes_w_t_b[3] = { glbParam->nCh_to_process_L2, glbParam->nEventsAVG, glbParam->nBins } ;
		allocate_memory_matrix( (void*)&errSigSet.alphaAer_meanErrSet, (int)3, (const int*)sizes_w_t_b, (const char*)"double" ) ;
		allocate_memory_matrix( (void*)&errSigSet.betaAer_meanErrSet , (int)3, (const int*)sizes_w_t_b, (const char*)"double" ) ;
		allocate_memory_matrix( (void*)&errSigSet.alphaAer_stdErrSet , (int)3, (const int*)sizes_w_t_b, (const char*)"double" ) ;
		allocate_memory_matrix( (void*)&errSigSet.betaAer_stdErrSet  , (int)3, (const int*)sizes_w_t_b, (const char*)"double" ) ;
	}
}

void CDataLevel_2::GetErrSetParam( strcGlobalParameters *glbParam )
{
	memset( errSigSet.alphaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel], 0, sizeof(double) * glbParam->nBins ) ;
	memset( errSigSet.alphaAer_stdErrSet [glbParam->indxCh_to_process][glbParam->evSel], 0, sizeof(double) * glbParam->nBins ) ;
	memset( errSigSet.betaAer_meanErrSet [glbParam->indxCh_to_process][glbParam->evSel], 0, sizeof(double) * glbParam->nBins ) ;
	memset( errSigSet.betaAer_stdErrSet  [glbParam->indxCh_to_process][glbParam->evSel], 0, sizeof(double) * glbParam->nBins ) ;

	for ( int b=0 ; b<glbParam->nBins ; b++ )
	{
		for ( int m=0 ; m < glbParam->MonteCarlo_N_SigSet_Err ; m++ )
		{
			errSigSet.alphaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = 
											errSigSet.alphaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] + 
											errSigSet.alphaAer_ErrSet[m][b] ;

			errSigSet.betaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = 
											errSigSet.betaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] + 
											errSigSet.betaAer_ErrSet[m][b] ;
		}
		errSigSet.alphaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = 
										errSigSet.alphaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] / glbParam->MonteCarlo_N_SigSet_Err ;
		errSigSet.betaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = 
										errSigSet.betaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] / glbParam->MonteCarlo_N_SigSet_Err ;
	}

	for ( int b=0 ; b<glbParam->nBins ; b++ )
	{
		for ( int j=0 ; j < glbParam->MonteCarlo_N_SigSet_Err ; j++ )
		{
			errSigSet.alphaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = errSigSet.alphaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] + 
							pow( (errSigSet.alphaAer_ErrSet[j][b] - errSigSet.alphaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b]), 2) ;

			errSigSet.betaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = errSigSet.betaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] + 
							pow( (errSigSet.betaAer_ErrSet[j][b] - errSigSet.betaAer_meanErrSet[glbParam->indxCh_to_process][glbParam->evSel][b]), 2) ;
		}

		errSigSet.alphaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = 
									sqrt(errSigSet.alphaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] / (glbParam->MonteCarlo_N_SigSet_Err-1) ) ;

		errSigSet.betaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] = 
									sqrt(errSigSet.betaAer_stdErrSet[glbParam->indxCh_to_process][glbParam->evSel][b] / (glbParam->MonteCarlo_N_SigSet_Err-1) ) ;
	}
}

void CDataLevel_2::AERONET_Data_Preparation( strcGlobalParameters *glbParam )
{
    if ( strcmp( aeronet_file, "NOT_FOUND") ==0 )
    {   // THE AERONET DATA FILE IS NOT SET IN THE CONFIGURATION FILE (AERONET_FILE variable). TRY TO DOWNLOAD IT
        printf("\nNo AERONET file set in the configuration file (AERONET_FILE variable). Trying to download it...\n") ;

        if ( (strcmp(aeronet_site_name, "NOT_FOUND") ==0) || (strcmp(aeronet_data_level, "NOT_FOUND") ==0) || (strcmp(aeronet_path, "NOT_FOUND") ==0) )
        { 	// IF THE AERONET CONFIGURATION IS WRONG...
            printf("*** Since AERONET_FILE is not set, both AERONET_PATH, AERONET_SITE_NAME and AERONET_DATA_LEVEL *must* be set in the configuration file to download the data. ***");
            printf("\n*** No AERONET data will be used in the run. ***") ;
        }
        else if ( (strcmp(aeronet_site_name, "NOT_FOUND") !=0) && (strcmp(aeronet_data_level, "NOT_FOUND") !=0) && (strcmp(aeronet_path, "NOT_FOUND") !=0) )
            Download_AERONET_Data( (strcGlobalParameters*)glbParam ) ;
    }
    else
    { // THE AERONET DATA FILE ALREADY EXIST
        if ( Check_AERONET_Data( (char*)aeronet_file) ==1 )
            Load_AERONET_Data( (strcGlobalParameters*)glbParam ) ;
        else
        {
            printf("\nError in the AERONET data file set in the configuration file. Check %s\n", aeronet_file) ;
            sprintf( aeronet_file, "NOT_FOUND") ;
        }
        printf("done\n") ;
    }
}

int CDataLevel_2::Download_AERONET_Data( strcGlobalParameters *glbParam )
{
	// RUN THE AERONET DOWNLOADER
	FILE *fp;
	char path[1000];

//! CHECK IF aeronet_site_name IS DEFINED IN THE FILE download_aeronet/aeronet_sites_2024.txt

	// AERONET DATE TO DOWNLOAD
	time_t t = (time_t) glbParam->Raw_Data_Start_Time_AVG[ (int)round(glbParam->nEventsAVG/2) ] ;
	// time_t t = (time_t) Start_Time_AVG_L2[ (int)round(glbParam->nEventsAVG/2) ] ;
	// struct tm* timeInfo = localtime( (const time_t*)&t );
	struct tm* timeInfo = gmtime( (const time_t*)&t );
	char date_initial[20], date_final[20] ;
	strftime( date_initial, sizeof(date_initial), "%Y-%m-%d", timeInfo ) ;
	strftime( date_final  , sizeof(date_final)  , "%Y-%m-%d", timeInfo ) ;
    printf("\nAERONET date to Download (date_initial): %s \t date_final= %s\n", date_initial, date_final);

	// AERONET DATA LEVEL TO DOWNLOAD
	if ( (strcmp(aeronet_data_level, "L1.0") ==0) || (strcmp(aeronet_data_level, "L10") ==0) )
		sprintf(aeronet_data_level, "10") ;
	else if ( (strcmp(aeronet_data_level, "L1.5") ==0) || (strcmp(aeronet_data_level, "L15") ==0) )
		sprintf(aeronet_data_level, "15") ;		
	else if ( (strcmp(aeronet_data_level, "L2.0") ==0) || (strcmp(aeronet_data_level, "L20") ==0) )
		sprintf(aeronet_data_level, "20") ;
	else
	{
		printf("\nWrong AERONET data level set in the configuration file (%s)\nSet to 10 (1.0)", aeronet_data_level) ;
		sprintf(aeronet_data_level, "10") ;
	}

	// FORMATING THE COMMAND TO RUN
	sprintf(path, "../lidar_env/bin/python3 ./download_aeronet/aeraod.py \"%s\" \"%s\" \"%s\" \"Aerosol Optical Depth (AOD) with Precipitable Water and Angstrom Parameter\" \"All points\" \"%s\" \"%s\"", aeronet_site_name, date_initial, date_final, aeronet_data_level, aeronet_path) ;
	printf("\n\nRuning AERONET DOWNLOADER:\n%s\n", path) ;

	// Open the command for reading 
	fp = popen(path, "r");
	if (fp == NULL)
	{
		printf("Error opening pipe!\n");
		return -1;
	}
	// Read the output a line at a time - output it 
	char buffer[1024];
	while (fgets(buffer, 1024, fp)!= NULL)
	{
		if ( strncmp(buffer, "Error downloading data:", 23) ==0 )
		{
			printf("\nError downloading AERONET data\n") ;
			sprintf(aeronet_file, "NOT_FOUND") ;
		}
		else if ( strncmp(buffer, "AERONET file already exist:", 27) ==0 )
		{
			sscanf(buffer, "AERONET file already exist: %s", aeronet_file ) ; // sprintf(aeronet_file, "/mnt/Disk-1_8TB/Argentina/AERONET_LPP/CEILAP-Comodoro_2020-03-05_to_2020-03-05_AOD10_All_points.txt") ;
			printf("\nAERONET file already exist ==> %s\n", aeronet_file) ;
		}
		else if ( strncmp(buffer, "Downloaded data to:", 19) ==0 )
		{
			sscanf(buffer, "Downloaded data to: %s", aeronet_file ) ;
			printf("\nDownloaded AERONET data to ==> %s\n", aeronet_file) ;
		}
	} // while (fgets(buffer, 1024, fp)!= NULL)

	// THERE IS A AERONET FILE (DOWNLOADED OR ALREADY SAVED)
	if ( strcmp(aeronet_file, "NOT_FOUND") !=0  )
	{
		if ( Check_AERONET_Data( (char*)aeronet_file) ==1 )
			Load_AERONET_Data( (strcGlobalParameters*)glbParam ) ;
	}
	
	pclose(fp);
	sleep(2) ;
	return 0 ;
}

int CDataLevel_2::Check_AERONET_Data( char *aeronet_file )
{
	FILE *file = fopen( aeronet_file, "r");
	if (file == NULL)
	{
		perror("Error opening file");
		return -1; // Return -1 to indicate an error
	}

	int lineCount = 0, data_level_found =0 ;
	char buffer[1024], *position; // Buffer to hold each line

	// Read the file line by line using fgets
	while (fgets(buffer, sizeof(buffer), file) != NULL)
	{
		lineCount++;
		
		position = strstr( buffer, "AERONET Data Download (Version 3 Direct Sun)" ) ;
		if (position !=NULL)
			data_level_found =1 ;
	}

	if ( data_level_found ==0 )
	{
		printf("\nAERONET data level must be \"Version 3 Direct Sun\" to work properly with LPP\n") ;
		fclose(file);
		sprintf(aeronet_file, "NOT_FOUND") ;
	}
	if ( lineCount <=8 )
	{
		printf("\nAERONET file (%s) seems to be corrupted or there is no data for the data level selected.\n No AERONET data will be used.\n", aeronet_file) ;
		fclose(file);
		sprintf(aeronet_file, "NOT_FOUND") ;
	}

	if ( strcmp(aeronet_file, "NOT_FOUND") !=0 )
		fclose(file);

	if ( (lineCount >8) && (data_level_found ==1) )
		return 1 ;
	else
		return -1 ;
}

void CDataLevel_2::Load_AERONET_Data( strcGlobalParameters *glbParam )
{
	// printf("\nLoading AERONET data for wavelength %d nm...\n", glbParam->iLambda[glbParam->indxWL_PDL2[glbParam->indxCh_to_process]]) ;
	printf("\nLoading AERONET data file: %s", aeronet_file ) ;
	printf("\nFor wavelength %d nm...\n", glbParam->iLambda[glbParam->indxWL_PDL2[glbParam->indxCh_to_process]]) ;

	char 	line[3000] ;
	char	sAOD_Aero[20], sHeader_Angstrom[50] ; // = {"440-675_Angstrom_Exponent"} 
	int		nAero_col =1 ;
	char	*l, strDate_AERONET[15], strTime_AERONET[15] ;
	char 	sAERONET_AOD_Angs[30] ;
	int 	indx_AOD_AERONET=-1, indx_Angs_AERONET=-1, indx_Date_AERONET=-1, indx_Time_AERONET=-1 ;
	double  AERONET_lambda ;

	i_Num_AERONET_data = 0 	;

 	FILE *fp = fopen( aeronet_file, "r");
	if (!fp)
	{
		printf( "Can't open %s file... exit\nAERONET data is no used and saved in the output NetCDF file.", aeronet_file );
		sprintf( aeronet_file, "NOT_FOUND") ;
	}
	else
	{
		// COUNT THE NUMBER OF DATA IN THE AERONET DATASET
		while( fgets(line, sizeof(line), fp)!= NULL )
        	i_Num_AERONET_data++ ;
		fseek(fp, 0, SEEK_SET) ;
		i_Num_AERONET_data = i_Num_AERONET_data -6 ; // AUTOMATIC

		// SKIP THE FIRST 5 LINES TILL THE HEADER, SO I CAN READ IT
		for ( int i=0 ; i<5 ; i++ )
			fgets(line, sizeof(line), fp) ;
		// READ THE AERONET HEADER
		fgets(line, sizeof(line), fp) ;

		// COUNT THE NUMBER OF COLUMNS
		for (int i = 0; line[i] != '\0'; i++)
		{
			if (line[i] == ',')
				nAero_col++;
        }
		// printf("\nAERONET lines: %d \t nAero_col: %d\n", i_Num_AERONET_data, nAero_col) ;

		switch ( glbParam->iLambda[glbParam->indxWL_PDL2[glbParam->indxCh_to_process]] ) // glbParam->chSel
		{
		case 351:
					sprintf( sAOD_Aero , "AOD_340nm" ) ;
					sprintf( sHeader_Angstrom, "340-440_Angstrom_Exponent" ) ;
					AERONET_lambda = 340 ;
					break;
		case 355:
					sprintf( sAOD_Aero , "AOD_340nm" ) ;
					sprintf( sHeader_Angstrom, "340-440_Angstrom_Exponent" ) ;
					AERONET_lambda = 340 ;
					break;
		case 532:
					sprintf( sAOD_Aero, "AOD_500nm" ) ;
					sprintf( sHeader_Angstrom, "440-675_Angstrom_Exponent" ) ;
					AERONET_lambda = 500 ;
					break;
		case 902:
					sprintf( sAOD_Aero, "AOD_870nm" ) ;
					sprintf( sHeader_Angstrom, "500-870_Angstrom_Exponent" ) ;
					AERONET_lambda = 870 ;
					break;
		case 1064:
					sprintf( sAOD_Aero, "AOD_1020nm" ) ;
					sprintf( sHeader_Angstrom, "500-870_Angstrom_Exponent" ) ;
					AERONET_lambda = 1020 ;
					break;
		};

		// FIND COLUMN INDEX FOR THE DATE, TIME, AOD AND ANGSTROM EXPONENT
		l = strtok( line, "," ) ; // TOKENIZE THE READ LINE
		for (int c =0; c <nAero_col ; c++)
		{
			if( (strncmp( l, "Date(dd:mm:yyyy)", 16 ) ==0) && (indx_Date_AERONET <0) )
				indx_Date_AERONET = c ;
			else if( (strncmp( l, "Time(hh:mm:ss)", 14 ) ==0) && (indx_Time_AERONET <0) )
				indx_Time_AERONET = c ;
			else if( (strncmp( l, sAOD_Aero, 10 ) ==0) && (indx_AOD_AERONET <0) )
				indx_AOD_AERONET = c ;
			else if( (strncmp( l, sHeader_Angstrom, 25 ) ==0) && (indx_Angs_AERONET <0) )
				indx_Angs_AERONET = c ;

			l = strtok( NULL, "," ) ;
		}
		// printf("\nsAOD_Aero= %s \t sHeader_Angstrom= %s", sAOD_Aero, sHeader_Angstrom) ;
		// printf( "\nindx_Date_AERONET= %d \t indx_Time_AERONET= %d \t indx_AOD_AERONET= %d \t indx_Angs_AERONET= %d \n", indx_Date_AERONET, indx_Time_AERONET, indx_AOD_AERONET , indx_Angs_AERONET ) ;

		if ( AERONET_time ==NULL )
		{
			{
				int sizes_AERONET[2] = { glbParam->nCh_to_process, i_Num_AERONET_data } ;
				allocate_memory_matrix( (void*)&AERONET_AOD    , 2, (const int*)sizes_AERONET, (const char*)"double" ) ;
				allocate_memory_matrix( (void*)&AERONET_Angs   , 2, (const int*)sizes_AERONET, (const char*)"double" ) ;
				int sizes_LidarTime[2] = { glbParam->nCh_to_process, glbParam->nEventsAVG } ;
				allocate_memory_matrix( (void*)&AOD_Lidar_Time , 2, (const int*)sizes_LidarTime, (const char*)"double" ) ;
				allocate_memory_matrix( (void*)&Angs_Lidar_Time, 2, (const int*)sizes_LidarTime, (const char*)"double" ) ;
			}
			AERONET_time = (int*) new int [ i_Num_AERONET_data ] ;
			// AERONET'S AOD TO LIDAR'S TIME AOD & ANGSTROM EXPONENT
			// AOD_Lidar_Time  = (double*) new double [glbParam->nEventsAVG] ;
			// Angs_Lidar_Time = (double*) new double [glbParam->nEventsAVG] ;
			for (int ch =0; ch < glbParam->nCh_to_process; ch++) 
			{
				for (int itime =0; itime < glbParam->nEventsAVG; itime++)
				{
					AOD_Lidar_Time [ch][itime] =-1 ;
					Angs_Lidar_Time[ch][itime] =-1 ;
				}
			}
		}

		struct tm   tm_Time_Aeronet ;
		tm_Time_Aeronet.tm_isdst = 0 ;    tm_Time_Aeronet.tm_gmtoff = round(glbParam->Time_Zone *60*60) ;
		for (int r =0; r <i_Num_AERONET_data ; r++)
		{
			fgets(line, sizeof(line), fp) ;

			l = strtok( line, "," ) ; // TOKENIZE THE READ LINE
			for (int c =0; c <nAero_col; c++)
			{
				if( c == indx_Date_AERONET )
				{
					sprintf( strDate_AERONET, "%s", l ) ; // READ AND FORMAT THE DATE
					sscanf ( strDate_AERONET, "%2d:%2d:%4d", &tm_Time_Aeronet.tm_mday, &tm_Time_Aeronet.tm_mon, &tm_Time_Aeronet.tm_year ) ;
					tm_Time_Aeronet.tm_mon  = tm_Time_Aeronet.tm_mon  -1	;
					tm_Time_Aeronet.tm_year = tm_Time_Aeronet.tm_year -1900 ;
				}
				else if( c == indx_Time_AERONET )
				{
					sprintf( strTime_AERONET, "%s", l) ; // READ AND FORMAT THE TIME
					sscanf ( strTime_AERONET, "%2d:%2d:%2d", &tm_Time_Aeronet.tm_hour, &tm_Time_Aeronet.tm_min, &tm_Time_Aeronet.tm_sec ) ;
					AERONET_time[r] =(int)( (int)timegm( (tm*)&tm_Time_Aeronet ) ) ; // SECONDS IN UTC
					// if ( r==0 )
					// 	printf("Start AERONET TIME= %s (%d) \n", strTime_AERONET, AERONET_time[r] ) ;
					// if ( r==i_Num_AERONET_data-1 )
					// 	printf("Stop AERONET TIME= %s (%d) \n", strTime_AERONET, AERONET_time[r] ) ;
				}
				else if( c == indx_AOD_AERONET )
				{
					sprintf(sAERONET_AOD_Angs, "%s", l) ;
					AERONET_AOD[glbParam->indxCh_to_process][r] = (double)atof( sAERONET_AOD_Angs ) ; 
				}
				else if ( c == indx_Angs_AERONET )
				{
					sprintf(sAERONET_AOD_Angs, "%s", l) ;
					AERONET_Angs[glbParam->indxCh_to_process][r] = (double)atof( sAERONET_AOD_Angs ) ; 
					break ;
				}
				l = strtok( NULL, "," ) ;
			}
// printf("\n\t%s - %s (%d) --> %lf - %lf\n", strDate_AERONET, strTime_AERONET, AERONET_time[r], AERONET_AOD[glbParam->indxCh_to_process][r], AERONET_Angs[glbParam->indxCh_to_process][r] ) ;
		} // for (int r =0; r <i_Num_AERONET_data ; r++)
		// CLEAN UP THE AERONET DATA
		for (int r = 0; r < i_Num_AERONET_data; r++) 
		{
			if (AERONET_AOD[glbParam->indxCh_to_process][r] == -999.0 || AERONET_Angs[glbParam->indxCh_to_process][r] == -999.0 || AERONET_time[r] == -999) 
			{
				for (int k = r; k < i_Num_AERONET_data - 1; k++) 
				{ // SHIFT ELEMENTS TO THE LEFT TO REMOVE THE INVALID DATA
					AERONET_AOD [glbParam->indxCh_to_process][k] = AERONET_AOD [glbParam->indxCh_to_process][k + 1] ;
					AERONET_Angs[glbParam->indxCh_to_process][k] = AERONET_Angs[glbParam->indxCh_to_process][k + 1] ;
					AERONET_time[k] = AERONET_time[k + 1] ;
				}
				i_Num_AERONET_data--;
				r--;
			}
// printf("\n\t(%d) -- %lf - %lf", AERONET_time[r], AERONET_AOD[glbParam->indxCh_to_process][r], AERONET_Angs[glbParam->indxCh_to_process][r] ) ;
		}
		
		double *err = new double [i_Num_AERONET_data] ;
		double 	min_err			;
		double 	lambda, lambda1, lambda2, lambda3	;
		int 	indx_err_min 	;
		int 	indx_time_AERO_after, indx_time_AERO_before 	;
		int 	mean_lidar_Time_AVG_L2 ;

		for (int t =0; t <glbParam->nEventsAVG ; t++) // LOOPS THROUGHT THE NUMBERS OF LIDAR EVENTS
		{
			mean_lidar_Time_AVG_L2 = (int) round( glbParam->Raw_Data_Start_Time_AVG[t]/2 + glbParam->Raw_Data_Stop_Time_AVG[t]/2 ) ;

			if ( (mean_lidar_Time_AVG_L2 > AERONET_time[0]) || ( mean_lidar_Time_AVG_L2  <AERONET_time[i_Num_AERONET_data-1]) )
			{
				// FIND THE CLOSEST AERONET TIME FOR Start_Time_AVG_L2[t]
				for (int at =0; at <i_Num_AERONET_data; at++)	err[at] = fabs(mean_lidar_Time_AVG_L2 - AERONET_time[at]) ;

				findIndxMin( (double*)&err[0], (int)0, (int)(i_Num_AERONET_data-1), (int*)&indx_err_min, (double*)&min_err ) ;
				
				if ( (indx_err_min ==0) && (mean_lidar_Time_AVG_L2<AERONET_time[0]) ) // IF LIDAR TIME IS BEFORE AERONET DATA MEASUREMENT TIME
				{
					AOD_Lidar_Time [glbParam->indxCh_to_process][t] = -1 ;
					Angs_Lidar_Time[glbParam->indxCh_to_process][t] = -1 ;
				}
				else if ( (indx_err_min == (i_Num_AERONET_data-1)) && ( mean_lidar_Time_AVG_L2 > AERONET_time[i_Num_AERONET_data-1] ) ) // IF LIDAR TIME IS AFTER AERONET DATA MEASUREMENT TIME
				{
					AOD_Lidar_Time [glbParam->indxCh_to_process][t] = -1 ;
					Angs_Lidar_Time[glbParam->indxCh_to_process][t] = -1 ;
				}
				else
				{
					if ( mean_lidar_Time_AVG_L2 < AERONET_time[indx_err_min] )
					{
						indx_time_AERO_before  = indx_err_min -1  ;
						indx_time_AERO_after   = indx_err_min     ;
					}
					else
					{
						indx_time_AERO_before = indx_err_min   	;
						indx_time_AERO_after  = indx_err_min +1	;
					}
// printf("\n AERONET_time before / after= %d / %d", AERONET_time[indx_time_AERO_before], AERONET_time[indx_time_AERO_after]) ;
// printf("\n mean_lidar_Time_AVG_L2= %d \n", mean_lidar_Time_AVG_L2 ) ;
// FIND THE AOD FOR THE LIDAR TIME AT THE AERONET WAVELENTH
					lambda1 = (double)( AERONET_time[indx_time_AERO_after] - AERONET_time[indx_time_AERO_before]) ;
					lambda2 = (double)( AERONET_AOD [glbParam->indxCh_to_process][indx_time_AERO_after] - AERONET_AOD [glbParam->indxCh_to_process][indx_time_AERO_before]) ;
					lambda  = (double)(lambda2 / lambda1) ;
					AOD_Lidar_Time[glbParam->indxCh_to_process][t] = lambda * ( mean_lidar_Time_AVG_L2 - AERONET_time[indx_time_AERO_before] ) + AERONET_AOD[glbParam->indxCh_to_process][indx_time_AERO_before] ;

					lambda2 = (double)( AERONET_Angs[glbParam->indxCh_to_process][indx_time_AERO_after] - AERONET_Angs[glbParam->indxCh_to_process][indx_time_AERO_before]) ;
					lambda  = (double)(lambda2 / lambda1) ;
					Angs_Lidar_Time[glbParam->indxCh_to_process][t] = lambda * ( mean_lidar_Time_AVG_L2 - AERONET_time[indx_time_AERO_before] ) + AERONET_Angs[glbParam->indxCh_to_process][indx_time_AERO_before] ;

// printf("\n AERONET_AOD before / after= %lf / %lf", AERONET_AOD[glbParam->indxCh_to_process][indx_time_AERO_before], AERONET_AOD[glbParam->indxCh_to_process][indx_time_AERO_after]) ;
// printf("\n AOD_Lidar_Time= %lf \t lambda= %2.3e \t lambda1= %2.3e \t lambda2= %2.3e ", AOD_Lidar_Time[t], lambda, lambda1, lambda2 ) ;

					// CONVERT TO THE LIDAR WAVELENGTH
					lambda1 = (double)(glbParam->iLambda[glbParam->indxWL_PDL2[glbParam->indxCh_to_process]]/AERONET_lambda ) ; // glbParam->chSel
					lambda2 = (double) pow( (double)lambda1, double(-Angs_Lidar_Time[glbParam->indxCh_to_process][t]) ) ;
					lambda3 = (double) AOD_Lidar_Time[glbParam->indxCh_to_process][t] * lambda2 ;
					AOD_Lidar_Time[glbParam->indxCh_to_process][t] = double( lambda3 ) ;
// printf("\n AOD_Lidar_Time= %lf \t Angs_Lidar_Time= %lf (at lidar wavelength %d)", AOD_Lidar_Time[t], Angs_Lidar_Time[t], glbParam->iLambda[glbParam->indxWL_PDL2[glbParam->indxCh_to_process]] ) ;
				}
			} // if ( (mean_lidar_Time_AVG_L2 > AERONET_time[0]) || ( mean_lidar_Time_AVG_L2  <AERONET_time[i_Num_AERONET_data-1]) )
			else
			{
				printf("\n\nThere is no AERONET data around the lidar profile, synergy won't be computed.") ;
				printf("\n mean_lidar_Time_AVG_L2= %d", mean_lidar_Time_AVG_L2 ) ;
				printf("\n AERONET_time[0]= %d \t AERONET_time[end]= %d", AERONET_time[0], AERONET_time[i_Num_AERONET_data-1] ) ;
				sprintf( aeronet_file, "NOT_FOUND") ;
			}
		} // for (int t =0; t <glbParam->nEventsAVG ; t++)
	} // else-if (!fp)
	fclose(fp);
}

/*
void CDataLevel_2::Fernald_1983( strcGlobalParameters *glbParam, int t, int c, strcMolecularData *dataMol )
{
	LRM = (double) dataMol->LR_mol ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "R_ref", "double" , (double*)&R_ref ) ;

	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "avg_Points_Fernald", "int", (int*)&glbParam->avg_Points_Fernald ) ;
	if ( glbParam->avg_Points_Fernald[c] >1 )
	{
		smooth( (double*)&pr2[t][c][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[c], (double*)pr2_s 			) ;
		smooth( (double*)glbParam->r  , (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[c], (double*)glbParam->r_avg ) ;
// printf("\nglbParam->r[0]: %lf\nglbParam->r[1]: %lf\nglbParam->r[2]: %lf\nglbParam->r[3]: %lf\n", glbParam->r[0], glbParam->r[1], glbParam->r[2], glbParam->r[3] ) ;
// printf("\nglbParam->r_avg[0]: %lf\nglbParam->r_avg[1]: %lf\nglbParam->r_avg[2]: %lf\nglbParam->r_avg[3]: %lf\n", glbParam->r_avg[0], glbParam->r_avg[1], glbParam->r_avg[2], glbParam->r_avg[3] ) ;

		for (int i =0; i <glbParam->nBins; i++)
		{
			pr2[t][c][i] 	= (double)pr2_s[i] 			 ;
			glbParam->r[i] 	= (double)glbParam->r_avg[i] ; 
		}
	}

	double 	pr2_Ref ;
	int 	avg_Half_Points_Fernald_Ref ;
	char reference_method_buf[128] = {0} ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "reference_method", "string", reference_method_buf, sizeof(reference_method_buf) ) ;
	string 	reference_method(reference_method_buf) ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "avg_Half_Points_Fernald_Ref", "int", (int*)&avg_Half_Points_Fernald_Ref ) ;

	double heightRef_Inversion_ASL ;
	ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "heightRef_Inversion_ASL" , "double" , (double*)&heightRef_Inversion_ASL ) ;

	if ( heightRef_Inversion_ASL >0 )
		indxRef_Fernald[glbParam->evSel] = (int)round( (heightRef_Inversion_ASL - glbParam->siteASL) /dzr ) ;
	else
	{
		indxRef_Fernald[glbParam->evSel] = (int)(glbParam->indxEndSig_ev[glbParam->evSel] - 2*avg_Half_Points_Fernald_Ref) ;
	}
	if ( strcmp( reference_method.c_str(), "MEAN" ) ==0 )
	{
			sum( (double*)&pr[t][0], (int)(indxRef_Fernald[glbParam->evSel] -avg_Half_Points_Fernald_Ref), (int)(indxRef_Fernald[glbParam->evSel] +avg_Half_Points_Fernald_Ref), (double*)&pr2_Ref ) ;
			pr2_Ref = pr2_Ref /(avg_Half_Points_Fernald_Ref +1) ;
			pr2_Ref = pr2_Ref * glbParam->r[indxRef_Fernald[glbParam->evSel]] * glbParam->r[indxRef_Fernald[glbParam->evSel]] ;
	}
	else if ( strcmp( reference_method.c_str(), "FIT" ) ==0 )
	{
		double *pr2Fit = (double*) new double[ glbParam->nBins ] ;
		strcFitParam fitParam ;
		fitParam.indxInitFit = indxRef_Fernald[glbParam->evSel] - avg_Half_Points_Fernald_Ref ;
		fitParam.indxEndFit  = indxRef_Fernald[glbParam->evSel] + avg_Half_Points_Fernald_Ref ;
		fitParam.nFit	  	 = fitParam.indxEndFit - fitParam.indxInitFit +1;
		// 	RayleighFit( (double*)&pr2[t][c][0], (double*)dataMol->pr2Mol, glbParam->nBins , "wOutB", "NOTall", (strcFitParam*)&fitParam, (double*)pr2Fit ) ;
		// pr2_Ref = pr2Fit[indxRef_Fernald[glbParam->evSel]] ;
			oLOp->Fit( (double*)&pr[t][0], (double*)dataMol->prMol, glbParam->nBins , "wOutB", "NOTall", (strcFitParam*)&fitParam, (double*)pr2Fit ) ;
		pr2_Ref = pr2Fit[indxRef_Fernald[glbParam->evSel]] * glbParam->r[indxRef_Fernald[glbParam->evSel]] * glbParam->r[indxRef_Fernald[glbParam->evSel]] ;
		delete pr2Fit ;
	}
	pr2_Ref = pr2_Ref *1.0 ;

	for( int i=0 ; i <glbParam->nBins ; i++  )
		pr2n[i] = pr2[t][c][i] /pr2_Ref ;

	double phi, p, ip, CalTerm, beta_Tot ;

	for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs
	{
		beta_Aer[t][l][indxRef_Fernald[glbParam->evSel]+1] = R_ref * dataMol->betaMol[indxRef_Fernald[glbParam->evSel]] - dataMol->betaMol[indxRef_Fernald[glbParam->evSel]] ;
		int invDirection = -1 ; // 1 = BACKWARD
		for( int i=indxRef_Fernald[glbParam->evSel] ; i >=indxInitSig ; i-- )
		{	// BACKWARD INVERSION - FERNALD 1983
			phi = (LR[l]-LRM) * ( dataMol->betaMol[i+1] + dataMol->betaMol[i] ) * invDirection * glbParam->dr ;
			p   = pr2n[i] * exp(-phi) ;

			CalTerm = pr2n[i+1] / ( beta_Aer[t][l][i+1] + dataMol->betaMol[i+1] ) ;
			ip = ( pr2n[i+1] + p ) * invDirection * glbParam->dr /2 ;

			beta_Tot = p / ( CalTerm - 2*LR[l] * ip ) ;
			beta_Aer[t][l][i]  = beta_Tot - dataMol->betaMol[i] ;
			alpha_Aer[t][l][i] = beta_Aer[t][l][i] * LR[l] ;
		}

		beta_Aer[t][l][indxRef_Fernald[glbParam->evSel]-1] = R_ref * dataMol->betaMol[indxRef_Fernald[glbParam->evSel]] - dataMol->betaMol[indxRef_Fernald[glbParam->evSel]] ;
		invDirection = 1 ; // 1 = FORWARD
		for ( int i=(indxRef_Fernald[glbParam->evSel]-1) ; i <=indxEndSig ; i++ )
		{	// FORWARD INVERSION - FERNALD 1983
			phi = (LR[l]-LRM) * ( dataMol->betaMol[i-1] + dataMol->betaMol[i] ) * invDirection * glbParam->dr ;
			p   = pr2n[i] * exp(-phi) ;
			
			CalTerm = pr2n[i-1] / ( beta_Aer[t][l][i-1] + dataMol->betaMol[i-1] ) ;
			ip = ( pr2n[i-1] + p ) * invDirection * glbParam->dr /2 ;

			beta_Tot = p / ( CalTerm - 2*LR[l] * ip ) ;
			beta_Aer[t][l][i]  = beta_Tot - dataMol->betaMol[i] ;
			alpha_Aer[t][l][i] = beta_Aer[t][l][i] * LR[l] ;
		}
		for (int i =0 ; i <indxInitSig; i++)
		{
			alpha_Aer[t][l][i] = alpha_Aer[t][l][indxInitSig] ;
			beta_Aer[t][l][i]  = beta_Aer[t][l][indxInitSig] ;
		}

		int indx_integral_max_range_for_AOD ;
		int integral_max_range_for_AOD ;
		ReadAnalysisParameter( (const char*)glbParam->FILE_PARAMETERS, "integral_max_range_for_AOD", "int", (int*)&integral_max_range_for_AOD ) ;
		indx_integral_max_range_for_AOD = (int)round(integral_max_range_for_AOD /glbParam->dr) ;

		smooth( (double*)&beta_Aer[t][l][0] , (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[c], (double*)&beta_Aer[t][l][0]  ) ;
		smooth( (double*)&alpha_Aer[t][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[c], (double*)&alpha_Aer[t][l][0] ) ;
		sum(    (double*)&alpha_Aer[t][l][0], (int)0, (int)indx_integral_max_range_for_AOD, (double*)&AOD_LR[t][l] ) ;
		AOD_LR[t][l] = AOD_LR[t][l] * glbParam->dr ;
		printf("\nAOD@LR = %lf --> %lf", LR[l], AOD_LR[t][l]) ;

	} // for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs
}
*/
// CDataLevel_2::FernaldInversion( strcGlobalParameters *glbParam, strcMolecularData *dataMol )
// {
// 	Elastic_Optical_Retrieval_PreProcessing ( (double*)pr2[glbParam->evSel][glbParam->chSel], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;

// 	printf("\n FernaldInversion()--> \nMax. Range= %lf ---- Ref. ranges: %lf - %lf m - Inversion range value: %f m \t Pr2(%d)= %2.3e\n", 
// 				glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel], glbParam->dr*indxRef_Fernald_Start[glbParam->evSel], 
// 				glbParam->dr*indxRef_Fernald_Stop[glbParam->evSel], indxRef_Fernald[glbParam->evSel] *glbParam->dr, 
// 				indxRef_Fernald[glbParam->evSel], pr2_Ref ) ;

// // ********************** FERNALD INVERSION **********************
// 	// for ( int lrLoop=0 ; lrLoop <LR_loop_Max ; lrLoop++ ) // LR_loop_Max = 1 en soft_coded_values.conf
// 	// {
// 	char fill_method[50] ;
// 	ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;
// 	for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs
// 	{
// 		FernaldInversion_Core( (double*)pr2[glbParam->evSel][glbParam->chSel], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol, (double)LR[l],
// 							   (double*)alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l], (double*)beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;

// 		if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0) && (strcmp(fill_method, "SLOPE")==0) )
// 		{	// IF THERE IS AERONET DATA TO COMPARE, COMPLETE THE LOWER PART OF THE PROFILES BASED THE CUMULATIVE INTEGRAL OF ALPHA.
// 			Fill_Lower_Ranges_Alpha_Slope( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], 
// 												(double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0], 
// 												(double)LR[l],
// 												(double)AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel],
// 												(strcGlobalParameters*)glbParam ) ;
// 		}

// 		if ( glbParam->avg_Points_Fernald[glbParam->chSel] >1 )
// 		{
// 			smooth( (double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0] ) ;
// 			smooth( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0] ) ;
// 		}

// 		sum( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;
// 		AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] = (double)(AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] * glbParam->dr) ;

// 		if ( (LR[l] == 50.0) && ( glbParam->iLambda[glbParam->chSel] == 532 ) )
// 		{	// COMPUTE CENTER OF MASS FOR LR=50 sr
// 			memset( (double*)dummy, 0, sizeof(double)*glbParam->nBins ) ;
// 			for (int i =0; i<glbParam->nBins ; i++) 
// 			{
// 				dummy[i] = beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][i] * glbParam->r[i] ;
// 			}
// 			double	cofm_num, cofm_den ;
// 			sum( (double*)&dummy[0]													   , (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&cofm_num ) ;
// 			sum( (double*)&beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&cofm_den ) ;
// 			CofM[glbParam->evSel] = cofm_num /cofm_den ;
// 		}
// 		// printf("\nAOD@LR = %lf --> %lf", fabs(LR[l]), AOD_LR[glbParam->evSel][l]) ;
// 	} // for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs

// 	// ? TAKE THE RIGHT LR: THE ONE OF THE SYNERGY OR THE PROFILES INVERTED WITH LR=50
// 	if ( strcmp( aeronet_file, "NOT_FOUND") !=0 )
// 	{ //! IF THERE **IS** AERONET DATA
// 		if ( AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0 )
// 		{ // IF THERE IS AERONET DATA FOR THE LIDAR TIME -> FIND THE BEST LR VALUE
// 			Find_Best_LR( (strcGlobalParameters*)glbParam ) ;
// 		}
// 		else
// 		{ // IF THERE IS **NOT** AERONET DATA FOR THE LIDAR TIME -> USE LR=50sr AS DEFAULT
// 			printf("\nThere is *NO* AERONET data for comparison at the lidar time. Lidar profiles inverted with LR=50 sr.\n") ;	
// 			int		indx_LR_50 = -1 ;
// 			for ( int l=0 ; l <nLRs ; l++ )
// 			{ // LOOP ACROSS LRs TO FIND LR=50 AND ITS INDEX
// 				if ( LR[l] == 50.0 ) // ! ASEGURARME QUE ESTE EN LOS LRs LEIDOS
// 				{
// 					indx_LR_50 = l ;
// 					break ;
// 				}
// 			}
// 			if ( indx_LR_50 == -1 )
// 			{
// 				LR[0] = 50.0   ;
// 				indx_LR_50 = 0 ;
// 			}
// 			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[indx_LR_50] ;
// 			AOD_inv[glbParam->indxCh_to_process][glbParam->evSel] = (double)AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50] ;
// 			for (int i =0; i <glbParam->nBins_Ch[glbParam->chSel]; i++)
// 			{
// 				alpha_Aer_synergy[glbParam->indxCh_to_process][glbParam->evSel][i] = (double) alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50][i] ;
// 				beta_Aer_synergy [glbParam->indxCh_to_process][glbParam->evSel][i] = (double) beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50][i] ;
// 			}
// 		}
// 	} // if ( strcmp( aeronet_file, "NOT_FOUND") !=0 ) --> IF THERE **IS** AERONET DATA
// 	else
// 	{ // THERE'S NO AERONET FILE. PARTICLE OPTICAL PROFILES ARE OBTAINED USING THE LRs SET IN THE CONFIGURATION FILE.
// 	  // IN CASE NO LRs WHERE CONFIGURED, LR=50 SR IS USED BY DEFAULT.
// 		printf("\nThere is NO AERONET data for comparison. ") ;
		
// 		if ( is_LR_set == false ) // LR[0] = 50 ALREADY LOADED
// 			printf("Since there are no LRs defined in the configuration file, LR=50 sr will be used as default.\n") ;	
// 		else
// 		{
// 			printf("\nError analysis performed using the first lidar ratio defined in the setting file (LR = %2.1lf sr).\n", LR[0]) ;	
// 			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[0] ;
// 		}
// 	}

// 	if ( glbParam->MonteCarlo_N_SigSet_Err >=1 )
// 	{
// 		printf("\nMonte Carlo error calculation for profile index %d and Channel: %d (%d nm) using LR= %2.1lf sr\r", glbParam->evSel, glbParam->chSel, glbParam->iLambda[glbParam->chSel], LR_inv[glbParam->indxCh_to_process][glbParam->evSel] ) ;
// 		MonteCarloRandomError( (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;
// 	}
// } // void CDataLevel_2::FernaldInversion( strcGlobalP

// void CDataLevel_2::FernaldInversion_Core_MonteCarlo( double *pr2_, strcGlobalParameters *glbParam, int m, strcMolecularData *dataMol, int indxStart, int indxStop )
// {
// 	memset( (double*)phi		  , 0, sizeof(double)*glbParam->nBins ) ;
// 	memset( (double*)p  		  , 0, sizeof(double)*glbParam->nBins ) ;
// 	memset( (double*)ip 		  , 0, sizeof(double)*glbParam->nBins ) ;
// 	memset( (double*)ipN		  , 0, sizeof(double)*glbParam->nBins ) ;
// 	memset( (double*)betaT		  , 0, sizeof(double)*glbParam->nBins ) ;
// 	memset( (double*)intAlphaMol_Ref_r, 0, sizeof(double)*glbParam->nBins ) ;

// 	memset( (double*)errSigSet.betaAer_ErrSet [m], 0, sizeof(double)*glbParam->nBins ) ;
// 	memset( (double*)errSigSet.alphaAer_ErrSet[m], 0, sizeof(double)*glbParam->nBins ) ;

// 	ka  = 1/fabs(LR_inv[glbParam->indxCh_to_process][glbParam->evSel]) ;
// 	KM_ = 1/dataMol->LR_mol ;

// 	// INTEGRALS ARE THRU SLANT PATH -> dr
// 	cumtrapz_norm( (double)glbParam->dr, (double*)dataMol->alphaMol_avg[glbParam->indxCh_to_process], (int)indxStart, (int)indxRef_Fernald[glbParam->evSel], (int)indxStop, (double*)intAlphaMol_Ref_r ) ;

// 	for( int i=indxStart ; i <=indxStop ; i++ )
// 	{
// 		pr2n[i] = pr2_[i] /pr2_Ref ;
// 		phi[i]	= 2*((KM_-ka)/ka) * intAlphaMol_Ref_r[i]  ;
// 		p[i]   	= pr2n[i] * exp(-phi[i]) ;
// 	}
// 	cumtrapz_norm( (double)glbParam->dr, (double*)p, (int)indxStart, (int)indxRef_Fernald[glbParam->evSel], (int)indxStop, (double*)ipN ) ;
// 	for ( int i=indxStart ; i <=indxStop ; i++ )
// 	{
// 		betaT[i] = p[i] / ( (1/(R_ref * dataMol->betaMol_avg[glbParam->indxCh_to_process][indxRef_Fernald[glbParam->evSel]])) - (2/ka) * ipN[i] ) ;
// 		if ( fpclassify(betaT[i]) == FP_NAN )
// 			betaT[i] = (double)DBL_MAX ;
// 	}

// 	for ( int i=indxStart ; i <= indxStop ; i++ )
// 	{
// 		errSigSet.betaAer_ErrSet [m][i] = betaT[i] - dataMol->betaMol_avg[glbParam->indxCh_to_process][i] ;
// 		errSigSet.alphaAer_ErrSet[m][i] = errSigSet.betaAer_ErrSet[m][i] * LR_inv[glbParam->indxCh_to_process][glbParam->evSel] ;
// 	}
// 	for (int i =0 ; i <= indxStart; i++)
// 	{	// CONSTANT VALUE BY DEFAULT
// 		errSigSet.betaAer_ErrSet [m][i] = errSigSet.betaAer_ErrSet[m][indxStart+1] ;
// 		errSigSet.alphaAer_ErrSet[m][i] = errSigSet.alphaAer_ErrSet[m][indxStart+1] ;
// 	}
// } // void CDataLevel_2::FernaldInversion_Core_MonteCarlo

// void CDataLevel_2::FernaldInversion_MonteCarlo( double *pr2_Noisy, strcMolecularData *dataMol, strcGlobalParameters *glbParam, const int m )
// {
// 	// Elastic_Optical_Retrieval_PreProcessing( (double*)pr2_Noisy, (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;

// 	FernaldInversion_Core_MonteCarlo( (double*)pr2_Noisy, (strcGlobalParameters*)glbParam, (int)m, (strcMolecularData*)dataMol, (int)glbParam->indxInitSig, (int)glbParam->nBins-1 ) ;

// 	char fill_method[50] ;
// 	ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;
// 	if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel]) && (strcmp(fill_method, "SLOPE")==0) )
// 	{	// IF THERE IS AERONET DATA TO COMPARE, COMPLETE THE LOWER PART OF THE PROFILES BASED THE CUMULATIVE INTEGRAL OF ALPHA.
// 		Fill_Lower_Ranges_Alpha_Slope( (double*)&errSigSet.alphaAer_ErrSet[m][0], 
// 											(double*)&errSigSet.betaAer_ErrSet [m][0], 
// 											(double)LR_inv[glbParam->indxCh_to_process][glbParam->evSel],
// 											(double)AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel],
// 											(strcGlobalParameters*)glbParam ) ;
// 	}

// } // void CDataLevel_2::FernaldInversion( double *pr2_, strcMolecularData *dataMol, strcGlobalParameters *glbParam )

// void CDataLevel_2::DiGirolamoInversion( strcGlobalParameters *glbParam, strcMolecularData *dataMol )
// {
// 	Solve_Reference_Height( (double*)pr2[glbParam->evSel][glbParam->chSel], (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;

// 	printf("\n DiGirolamoInversion()--> \nMax. Range= %lf ---- Ref. ranges: %lf - %lf m - Inversion range value: %f m \t Pr2(%d)= %2.3e\n", 
// 				glbParam->rEndSig_ev_ch[glbParam->evSel][glbParam->chSel], glbParam->dr*indxRef_Fernald_Start[glbParam->evSel], 
// 				glbParam->dr*indxRef_Fernald_Stop[glbParam->evSel], indxRef_Fernald[glbParam->evSel] *glbParam->dr, 
// 				indxRef_Fernald[glbParam->evSel], pr2_Ref ) ;

// // ********************** DIGIROLAMO INVERSION **********************
// 	char fill_method[50] ;
// 	ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;
// 	for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs
// 	{
// 		DiGirolamoInversion_Core( (double*)pr2[glbParam->evSel][glbParam->chSel], (const strcGlobalParameters*)glbParam, (const strcMolecularData*)dataMol, (int)l ) ;

// 		if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0) && (strcmp(fill_method, "SLOPE")==0) )
// 		{	// IF THERE IS AERONET DATA TO COMPARE, COMPLETE THE LOWER PART OF THE PROFILES BASED THE CUMULATIVE INTEGRAL OF ALPHA.
// 			Fill_Lower_Ranges_Alpha_Slope( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], 
// 												(double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0], 
// 												(double)LR[l],
// 												(double)AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel],
// 												(strcGlobalParameters*)glbParam ) ;
// 		}

// 		if ( glbParam->avg_Points_Fernald[glbParam->chSel] >1 )
// 		{
// 			smooth( (double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)&beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][l][0] ) ;
// 			smooth( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)(glbParam->nBins-1), (int)glbParam->avg_Points_Fernald[glbParam->chSel], (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0] ) ;
// 		}

// 		sum( (double*)&alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] ) ;
// 		AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] = (double)(AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][l] * glbParam->dr) ;

// 		if ( (LR[l] == 50.0) && ( glbParam->iLambda[glbParam->chSel] == 532 ) )
// 		{	// COMPUTE CENTER OF MASS FOR LR=50 sr
// 			memset( (double*)dummy, 0, sizeof(double)*glbParam->nBins ) ;
// 			for (int i =0; i<glbParam->nBins ; i++) 
// 			{
// 				dummy[i] = beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][i] * glbParam->r[i] ;
// 			}
// 			double	cofm_num, cofm_den ;
// 			sum( (double*)&dummy[0]													   , (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&cofm_num ) ;
// 			sum( (double*)&beta_Aer[glbParam->indxCh_to_process][glbParam->evSel][l][0], (int)0, (int)indxRef_Fernald[glbParam->evSel], (double*)&cofm_den ) ;
// 			CofM[glbParam->evSel] = cofm_num /cofm_den ;
// 		}
// 		// printf("\nAOD@LR = %lf --> %lf", fabs(LR[l]), AOD_LR[glbParam->evSel][l]) ;
// 	} // for ( int l=0 ; l <nLRs ; l++ ) // LOOP ACROSS LRs

// 	// ? TAKE THE RIGHT LR: THE ONE OF THE SYNERGY OR THE PROFILES INVERTED WITH LR=50
// 	if ( strcmp( aeronet_file, "NOT_FOUND") !=0 )
// 	{ //! IF THERE **IS** AERONET DATA
// 		if ( AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel] >=0 )
// 		{ // IF THERE IS AERONET DATA FOR THE LIDAR TIME -> FIND THE BEST LR VALUE
// 			Find_Best_LR( (strcGlobalParameters*)glbParam ) ;
// 		}
// 		else
// 		{ // IF THERE IS **NOT** AERONET DATA FOR THE LIDAR TIME -> USE LR=50sr AS DEFAULT
// 			printf("\nThere is *NO* AERONET data for comparison at the lidar time. Lidar profiles inverted with LR=50 sr.\n") ;	
// 			int		indx_LR_50 = -1 ;
// 			for ( int l=0 ; l <nLRs ; l++ )
// 			{ // LOOP ACROSS LRs TO FIND LR=50 AND ITS INDEX
// 				if ( LR[l] == 50.0 ) // ! ASEGURARME QUE ESTE EN LOS LRs LEIDOS
// 				{
// 					indx_LR_50 = l ;
// 					break ;
// 				}
// 			}
// 			if ( indx_LR_50 == -1 )
// 			{
// 				LR[0] = 50.0   ;
// 				indx_LR_50 = 0 ;
// 			}
// 			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[indx_LR_50] ;
// 			AOD_inv[glbParam->indxCh_to_process][glbParam->evSel] = (double)AOD_LR[glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50] ;
// 			for (int i =0; i <glbParam->nBins_Ch[glbParam->chSel]; i++)
// 			{
// 				alpha_Aer_synergy[glbParam->indxCh_to_process][glbParam->evSel][i] = (double) alpha_Aer[glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50][i] ;
// 				beta_Aer_synergy [glbParam->indxCh_to_process][glbParam->evSel][i] = (double) beta_Aer [glbParam->indxCh_to_process][glbParam->evSel][indx_LR_50][i] ;
// 			}
// 		}
// 	} // if ( strcmp( aeronet_file, "NOT_FOUND") !=0 ) --> IF THERE **IS** AERONET DATA
// 	else
// 	{ // THERE'S NO AERONET FILE. PARTICLE OPTICAL PROFILES ARE OBTAINED USING THE LRs SET IN THE CONFIGURATION FILE.
// 	  // IN CASE NO LRs WHERE CONFIGURED, LR=50 SR IS USED BY DEFAULT.
// 		printf("\nThere is NO AERONET data for comparison. ") ;
		
// 		if ( is_LR_set == false ) // LR[0] = 50 ALREADY LOADED
// 			printf("Since there are no LRs defined in the configuration file, LR=50 sr will be used as default.\n") ;	
// 		else
// 		{
// 			printf("\nError analysis performed using the first lidar ratio defined in the setting file (LR = %2.1lf sr).\n", LR[0]) ;	
// 			LR_inv [glbParam->indxCh_to_process][glbParam->evSel] = (double)LR[0] ;
// 		}
// 	}

// 	if ( glbParam->MonteCarlo_N_SigSet_Err >=1 )
// 	{
// 		printf("\nMonte Carlo error calculation for profile index %d and Channel: %d (%d nm) using LR= %2.1lf sr\r", glbParam->evSel, glbParam->chSel, glbParam->iLambda[glbParam->chSel], LR_inv[glbParam->indxCh_to_process][glbParam->evSel] ) ;
// 		MonteCarloRandomError( (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;
// 	}
// } // void CDataLevel_2::DiGirolamoInversion( strcGlobalParameters *glbParam, strcMolecularData *dataMol)

// void CDataLevel_2::DiGirolamoInversion_Core_MonteCarlo( double *pr2_, strcGlobalParameters *glbParam, strcMolecularData *dataMol, int m )
// {
//     const int nBins = glbParam->nBins;
//     const int indx_Ref = indxRef_Fernald[glbParam->evSel];
//     if (nBins <= 0 || indx_Ref < 0 || indx_Ref >= nBins) 
// 	{
//         return;
//     }

//     int indxInitSig = glbParam->indxInitSig;
//     if (indxInitSig < 0) 
// 	{
//         indxInitSig = 0;
//     } else if (indxInitSig >= nBins) 
// 	{
//         indxInitSig = nBins - 1;
//     }

//     double * __restrict__ B = (double *)malloc((size_t)nBins * sizeof(double));
//     if (!B) 
// 	{
//         return;
//     }

//     const double* __restrict__ r            = (double*)glbParam->r;
//     const double* __restrict__ TM2r         = (double*)dataMol->TM2r[glbParam->indxCh_to_process];
//     const double* __restrict__ betaMol      = (double*)dataMol->betaMol[glbParam->indxCh_to_process];
//     double* __restrict__ betaPar_ite        = (double*)errSigSet.betaAer_ErrSet [m] ;	memset( (double*)betaPar_ite , 0, sizeof(double)*glbParam->nBins ) ;
//     double* __restrict__ alphaPar_ite       = (double*)errSigSet.alphaAer_ErrSet[m] ;	memset( (double*)alphaPar_ite, 0, sizeof(double)*glbParam->nBins ) ;
//     const double lr                         = LR_inv[glbParam->indxCh_to_process][glbParam->evSel] ;

//     if (pr2_Ref == 0.0 || !std::isfinite(pr2_Ref) || TM2r[indx_Ref] == 0.0)
//     {
//         free(B);
//         return;
//     }

//     const double scale_B = (betaMol[indx_Ref] * TM2r[indx_Ref]) /pr2_Ref ; // pr2_[indx_Ref];
//     const int last       = nBins - 1;
//     const int max_ite    = 100  ;
//     const double tol     = 0.05 ;
//     const double tol_sq  = tol * tol;

//     /* Initial backward sweep before loop:
//      * Compute B[j], initial betaPar_ite[j], and initial inv_Tp2[j] = 1 / Tp2_back_ite_r[j]
//      * all in a single backward pass! We store inv_Tp2[j] in alphaPar_ite[j]. */
//     B[last] = (TM2r[last] != 0.0) ? (pr2_[last] * scale_B / TM2r[last]) : 0.0;
//     double b_next = B[last] - betaMol[last];
//     betaPar_ite [last] = b_next;
//     alphaPar_ite[last] = 1.0;

//     double two_beta_int = 0.0;
//     for (int j = last - 1; j >= 0; j--) 
// 	{
//         B[j] = (TM2r[j] != 0.0) ? (pr2_[j] * scale_B / TM2r[j]) : 0.0;
//         double b_curr = B[j] - betaMol[j];
//         betaPar_ite[j] = b_curr;

//         double dr_flip = r[j] - r[j + 1];
//         two_beta_int += dr_flip * (b_curr + b_next);
//         b_next = b_curr;

//         // alphaPar_ite[j] = safe_exp_bounded(lr * two_beta_int);
// 		alphaPar_ite[j] = exp(lr * two_beta_int);
//     }

//     /* Iterative refinement:
//      * Because the backward cumulative integral at index j only depends on indices j..last,
//      * the intermediate profile update, the first backward integration, the final profile
//      * update, the convergence norm accumulation, AND the next iteration's backward
//      * integration can all be fused into ONE SINGLE backward sweep per iteration! */
//     for (int i = 1; i <= max_ite; i++) 
// 	{
//         double b_old_last = betaPar_ite[last];
//         double b_mid_next = B[last] - betaMol[last]; /* Since inv_Tp2[last] == 1.0 */
//         double b_new_next = b_mid_next;              /* Since inv_Tp2_mid[last] == 1.0 */

//         betaPar_ite[last]  = b_new_next;
//         alphaPar_ite[last] = 1.0;

//         double two_beta_mid_int = 0.0;
//         double two_beta_new_int = 0.0;

//         double sum_sq_diff = 0.0;
//         double sum_sq_prev = 0.0;
//         if (last >= indxInitSig) 
// 		{
//             double diff = b_new_next - b_old_last;
//             sum_sq_diff += diff * diff;
//             sum_sq_prev += b_old_last * b_old_last;
//         }

//         for (int j = last - 1; j >= 0; j--) 
// 		{
//             double b_old   = betaPar_ite[j];
//             double inv_Tp2 = alphaPar_ite[j];
//             double b_j     = B[j];
//             double b_mol   = betaMol[j];

//             /* First half-step at bin j */
//             double b_mid = b_j * inv_Tp2 - b_mol;

//             double dr_flip = r[j] - r[j + 1];
//             two_beta_mid_int += dr_flip * (b_mid + b_mid_next);
//             b_mid_next = b_mid;

//             /* Second half-step at bin j */
//             // double inv_Tp2_mid = safe_exp_bounded(lr * two_beta_mid_int);
// 			double inv_Tp2_mid = exp(lr * two_beta_mid_int) ;
//             double b_new = b_j * inv_Tp2_mid - b_mol;
//             betaPar_ite[j] = b_new;

//             /* Precompute inv_Tp2 at bin j for the next iteration (i + 1) */
//             two_beta_new_int += dr_flip * (b_new + b_new_next);
//             b_new_next = b_new;
//             // alphaPar_ite[j] = safe_exp_bounded(lr * two_beta_new_int);
// 			alphaPar_ite[j] = exp(lr * two_beta_new_int) ;

//             if (j >= indxInitSig) 
// 			{
//                 double diff = b_new - b_old;
//                 sum_sq_diff += diff * diff;
//                 sum_sq_prev += b_old * b_old;
//             }
//         }

//         if (sum_sq_prev > 0.0 && sum_sq_diff <= tol_sq * sum_sq_prev) 
// 		{
//             // printf("\nExiting in iteration number %d\n", i);
//             break;
//         }
//     }

//     free(B);

// 	for (int i=indxInitSig ; i< nBins ; i++)
// 	{
// 		alphaPar_ite[i] = betaPar_ite[i] * lr ;
// 	}
// 	for (int i =0 ; i <indxInitSig ; i++)
// 	{ // CONFIGURATION BY DEFAULT: FILLING THE LOWER RANGES WITH THE FIRST VALUE OF THE INVERTED PROFILE (i.e., AT indxStart) AS A CONSTANT VALUE
// 		betaPar_ite [i] = betaPar_ite [indxInitSig] ;
// 		alphaPar_ite[i] = alphaPar_ite[indxInitSig] ;
// 	}
// } // void CDataLevel_2::DiGirolamoInversion_Core_MonteCarlo

// void CDataLevel_2::DiGirolamoInversion_MonteCarlo( double *pr2_Noisy, strcMolecularData *dataMol, strcGlobalParameters *glbParam, const int m )
// {
// 	Elastic_Optical_Retrieval_PreProcessing( (double*)pr2_Noisy, (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol ) ;

// 	DiGirolamoInversion_Core_MonteCarlo( (double*)pr2_Noisy, (strcGlobalParameters*)glbParam, (strcMolecularData*)dataMol, (int)m ) ;

// 	char fill_method[50] ;
// 	ReadAnalysisParameter( (char*)glbParam->FILE_SOFT_CODED_VALUES, (const char*)"FILL_ALPHA_LOWER_RANGES_METHOD", (const char*)"string", (char*)fill_method, 50 ) ;
// 	if ( (strcmp( aeronet_file, "NOT_FOUND") !=0) && (AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel]) && (strcmp(fill_method, "SLOPE")==0) )
// 	{	// IF THERE IS AERONET DATA TO COMPARE, COMPLETE THE LOWER PART OF THE PROFILES BASED THE CUMULATIVE INTEGRAL OF ALPHA.
// 		Fill_Lower_Ranges_Alpha_Slope( (double*)&errSigSet.alphaAer_ErrSet[m][0], 
// 											(double*)&errSigSet.betaAer_ErrSet [m][0], 
// 											(double)LR_inv[glbParam->indxCh_to_process][glbParam->evSel],
// 											(double)AOD_Lidar_Time[glbParam->indxCh_to_process][glbParam->evSel],
// 											(strcGlobalParameters*)glbParam ) ;
// 	}

// } // void CDataLevel_2::DiGirolamoInversion_MonteCarlo( double *pr2_, strcGlobalParameters *glbParam )
