
#pragma once

#ifndef CDATALEVEL_2_H
#define CDATALEVEL_2_H

#include <string>
#include <cmath>
#include <cstdlib>
#include <cfloat>
#include "lidarDataTypes.hpp" // LIDAR DATA TYPE DEFINITIONS
#include "CLidar_Operations.hpp"
class CMolecularData ;

class CDataLevel_2  
{
	public:
		CDataLevel_2( strcGlobalParameters* ) ;
		~CDataLevel_2()  					  ;
		void 	Solve_Reference_Height		( double*, strcGlobalParameters*, strcMolecularData*			  		) ;
		void 	Elastic_Optical_Retrieval	( 		   strcGlobalParameters*, strcMolecularData* 					) ;
		void 	Elastic_Optical_Retrieval_PreProcessing( double*, strcGlobalParameters*, strcMolecularData*					) ;
		void 	Fill_Lower_Ranges_Alpha_Slope( double*, double*, double, double, strcGlobalParameters*				) ;
		int 	AngstromProfiles( strcGlobalParameters* 										 		) ;
		void 	Raman_Inversion ( strcGlobalParameters*, strcMolecularData* 					 		) ;
		void 	Find_Best_LR    ( strcGlobalParameters* 										 		) ;
		void 	Find_Ref_Range  (strcGlobalParameters*										     		) ;
		// void 	Find_Ref_Range_v1 (strcGlobalParameters*, strcMolecularData *						) ;

		void 	AllocateMemory_L2( strcGlobalParameters* ) 						   ;
		// void  	GetMemStrcErrorSigSet( strcErrorSignalSet*, int, int ) 			   ;
		void 	MonteCarloRandomError( strcGlobalParameters*, strcMolecularData* ) ;
		// void 	MonteCarloSystematicError	( double*,          strcGlobalParameters*, strcMolecularData*, strcIndexMol*, strcFernaldInversion*, strcErrorSignalSet* ) ;
		// void 	GetErrSetParam( char*, int, int, double, strcErrorSignalSet* ) ;
		void 	GetErrSetParam( strcGlobalParameters* ) ;
		void 	save_csv_file_prnoisy( strcGlobalParameters*, int, int ) ;
		void 	save_csv_file_beta_mean_std( strcGlobalParameters*, int, int ) ;

		void	AERONET_Data_Preparation( strcGlobalParameters* ) ;
		int 	Download_AERONET_Data( strcGlobalParameters* ) ;
		void 	Load_AERONET_Data    ( strcGlobalParameters* ) ;
		int 	Check_AERONET_Data   ( char* 				 ) ;

		CLidar_Operations 	*oLOp 					;
	    double  ****alpha_Aer = nullptr			    ; // [ch][ev][lr][bin]
	    double  ****beta_Aer  = nullptr				; // [ch][ev][lr][bin]
		double *aod_r								;
		double *tp2_r								;
		double  ***Ki_Fernald = nullptr				;
	    double  ***alpha_Aer_synergy = nullptr		;
	    double  ***beta_Aer_synergy  = nullptr		;
		double  *CofM = nullptr						;
		double  **AngstromExp_355_532 = nullptr		;
		double  ***AOD_LR = nullptr					;
		double	**LR_inv = nullptr					;
		double	**AOD_inv= nullptr					;
		double  ***pr2 = nullptr					;
		double  ***pr  = nullptr					;
		double  ***data_File_L0    = nullptr, ***data_File_L2 = nullptr   ;
		double  ***data_File_L2_std = nullptr ;
		double  *dummy = nullptr, *pr2_s = nullptr      ;
		double  dzr = 0									;
		double  LRM = 0									;	
		double  *LR = nullptr							;
		int		LR_loop_Max = 1							;	
		char	*aeronet_file = nullptr					;
		char	*aeronet_data_level = nullptr			;
		char	*aeronet_path = nullptr					;
		char	*aeronet_site_name = nullptr			;
		int		nLRs = 0								;
		int 	indxInitSig = 0, indxEndSig = 0, *indxRef_Fernald = nullptr;

		double 	**AOD_Lidar_Time = nullptr				;
		double 	**Angs_Lidar_Time= nullptr				;
		double 	**AERONET_AOD 	= nullptr				;
		double 	**AERONET_Angs 	= nullptr				;
		int		*AERONET_time	= nullptr				;
		int		i_Num_AERONET_data = 0					;

		double 	pr2_Ref = 0;
		int 	avg_Half_Points_Fernald_Ref = 0;
		double	heightRef_Inversion_ASL = 0, heightRef_Inversion_Start_ASL = 0, heightRef_Inversion_Stop_ASL = 0 ;
		double  ka = 0  ;
		double  KM_ = 0;

		double 	*pr2n = nullptr					;
		double 	*phi = nullptr					;
		double 	*p = nullptr					;
		double 	*ip = nullptr					;
		double 	*ipN = nullptr					;
		double 	*betaT = nullptr				;
		double  *betaMol_Fit = nullptr			;
		double 	*intAlphaMol_Ref_r = nullptr  	;
		double  R_ref = 0						;
		strcErrorSignalSet 	errSigSet 			;

		int		indxMin_absDiff = 0;
		double  minDiff = 0		;
		std::string 	reference_method = "";
		char	inversion_method[50] = "" ;

	private:
		void 	FernaldInversion_Core                    ( double*, strcGlobalParameters*, strcMolecularData*, double, double*, double* 	) ;
		void 	DiGirolamoInversion_Core                 ( const double* __restrict__, const strcGlobalParameters* __restrict__,const strcMolecularData* __restrict__, double, double*, double* ) ;
		void 	DiGirolamoInversion_Core_v0              ( const double* __restrict__, const strcGlobalParameters* __restrict__,const strcMolecularData* __restrict__, double, double*, double* ) ;
		int 	*indxRef_Fernald_Start = nullptr, *indxRef_Fernald_Stop = nullptr ;
		bool	is_LR_set = false ; // TO KNOW IF LR IS SET IN THE CONFIGURATION FILE.

		#ifndef M_PI
		#define M_PI 3.14159265358979323846264338327950288
		#endif
		inline double RandU()
		{
			return ((double) rand() + 1.0) / ((double) RAND_MAX + 1.0) ;
		}
		inline double RandN2(double mu, double sigma)
		{
			double u1 = RandU() ;
			double u2 = RandU() ;
			return mu + sigma * sqrt(-2.0 * log(u1)) * cos(2.0 * M_PI * u2) ;
		}
} ;

#endif