#pragma once

#ifndef CLIDAR_OPERATIONS_H
#define CLIDAR_OPERATIONS_H

#include "lidarDataTypes.hpp" // LIDAR DATA TYPE DEFINITIONS
// #include "CMolecularData.hpp"
class CMolecularData ;

class CLidar_Operations
{
public:
    CLidar_Operations( strcGlobalParameters* ) ;
    ~CLidar_Operations();

    strcFitParam    fitParam                ;
    double          prMean, prMolMean       ;
    double          *dummy, *dummy1         ;
    int 	        nBiasRes_Auto =5        ; 
    int 	        nWinSize = 0            ;
    double          bias_pre_trigger = 0.0, bkg_mean = 0.0, bkg_std = 0.0  ;
    int 	        nLoopFindBias =5        ;

    int                 avg_Points_Cloud_Mask, deltaNorm, stepScanCloud, DELTA_RANGE_LIM_BINS, CLOUD_MIN_THICK ;
    double              std_factor_layer_mask   ;
    std::string	        compute_pbl_mask, compute_layer_mask ;
    strcCloudProfiles 	*cloudProfiles 		;
    strcIndexMol      	*indxMol  	 		;
    void    Layer_Mask			  ( const double*, strcMolecularData*   , strcGlobalParameters*                 ) ;
    void    Get_PBL_Mask          ( double*, strcGlobalParameters*, strcMolecularData*, double                  ) ;
    void    GetCloudLimits        ( strcGlobalParameters*                                                       ) ;
    void    FilterThinClouds      ( strcGlobalParameters*, int*                                                 ) ;

    void    MakeRangeCorrected( strcLidarSignal*, strcGlobalParameters*, strcMolecularData*                     ) ;
    void    MakeRangeCorrected( strcLidarSignal*, strcGlobalParameters*, double**, strcMolecularData*           ) ;

    void    BiasCorrection      ( double*, strcGlobalParameters*, CMolecularData*                               ) ;

    // void    Find_Max_Range      ( double*, strcMolecularData*, strcGlobalParameters*                            ) ;
    void    Find_Max_Mol_Range      ( double*, strcMolecularData*, strcGlobalParameters*, int                       ) ;
    void 	Find_Ref_Range          ( double*, strcGlobalParameters*, strcMolecularData*, int*, int*                ) ;

    // void    Remove_Cloud_Mol_Range( double*, strcGlobalParameters*, strcMolecularData*                          ) ;
    void    Remove_Bkg_Mol_Range  ( double*, strcGlobalParameters*, strcMolecularData*                          ) ;
    void    Bias_Substraction_Auto( double*, CMolecularData*, strcGlobalParameters*, double*, double*        ) ;
    void 	Bias_Substraction_Mean( double*, strcMolecularData*, strcGlobalParameters*, double*                 ) ;
    void 	Bias_Substraction_Pre_Trigger( double*, strcGlobalParameters*, double*          ) ;
    void 	Bias_Substraction_MolFit(CMolecularData*, const double*, strcGlobalParameters*, double*          ) ;

    void    Lidar_Signals_Corrections( strcGlobalParameters*, CMolecularData*, double**, double**, double***, double*** ) ;

    void    Average_in_Time_Lidar_Profiles( strcGlobalParameters*, double***, double***, int*, int*, int*, int* ) ;
    void    GetStandarError( strcGlobalParameters*, double***, double***, double*** ) ;
    void    Gluing_Procedure   ( strcGlobalParameters*, double*** ) ;
    void    Gluing_Procedure_Automatic( strcGlobalParameters*, double***,
                                        double r_th = 0.9, int delta_z = 1, double m_slope = 2.0, double n_stability = 1.0,
                                        double*** data_File_std = nullptr ) ;
    bool    Automatic_Gluing_SCC( const double* Sn, const double* Sf, const double* range_m, int nBins,
                                  int z0_initial, int z1_initial, double r_th, int delta_z,
                                  double m_slope, double n_stability,
                                  int &out_zg, int &out_z0_opt, int &out_z1_opt,
                                  double &out_K, double &out_dK ) ;
    void    GluingLidarSignals( strcGlobalParameters*, double*** ) ;
    void    Find_Gluing_Ranges( strcGlobalParameters*, double*** ) ;

    void    Fit         ( double*, double*, int, const char*, const char*, strcFitParam*, double* ) ;
    void    RayleighFit ( double*, double*, int,                           strcFitParam*, double* ) ;

    void 	TransmissionMethod_pr( double*, strcGlobalParameters*, strcMolecularData*, int, int, double* ) ;

    void 	ODcut	 			 ( double*, strcMolecularData*, strcGlobalParameters*, strcFitParam*, int* ) ;

private:
    void	GetMem_indxMol      ( strcGlobalParameters* ) ;
    void 	GetMem_cloudProfiles( strcGlobalParameters* ) ;

    double  *pr_misc, *pr2_i, *prS  ;

	double 	*errRMS_Bias, *coeff ;
	double  *b_i                 ;

    static bool LinearFitThroughOrigin( const double *x, const double *y, int startIdx, int endIdx, double &K, double &delta_K ) ;
    static bool LinearFitSlope( const double *x, const double *y, int startIdx, int endIdx, double &k, double &delta_k, double &intercept ) ;
};

#endif