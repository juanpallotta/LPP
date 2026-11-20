/**
 * @author Juan V. Pallotta (juanpallotta@gmail.com)
 * @brief Code to process data level 2 lidar signals.
 * @date 2021-06-08
 */

#include <stdio.h>
#include <math.h>
#include <string.h>
#include <cstdlib>
#include <sys/stat.h>
#include <ctime>
#include <assert.h>
#include <netcdf>

// LIDAR LIBRARY ANALISYS
#include "../libLidar/lidarMathFunc.hpp"
#include "../libLidar/libLidar.hpp"
#include "../libLidar/CDataLevel_1.hpp"
#include "../libLidar/CDataLevel_2.hpp"
#include "../libLidar/CNetCDF_Lidar.hpp"
#include "../libLidar/CMolecularData.hpp"

int main( int argc, char *argv[] )
{
    printf("\n\n---- lidarAnalisys_PDL2 (START) -----------------------------------------------------------------------------\n\n") ;
 
    strcGlobalParameters    glbParam  ;

	sprintf( glbParam.FILE_PARAMETERS , "%s", argv[3] ) ;
    sprintf( glbParam.exeFile         , "%s", argv[0] ) ;

    glbParam.Path_File_In  = (char*) new char[500] ;
    glbParam.Path_File_Out = (char*) new char[500] ;
    sprintf( glbParam.Path_File_In , "%s", argv[1] ) ;
    sprintf( glbParam.Path_File_Out, "%s", argv[2] ) ;

    printf("\n Path_File_In --> %s ", glbParam.Path_File_In  ) ;
    printf("\n Path_File_Out --> %s", glbParam.Path_File_Out ) ;
    printf("\n Settings File --> %s\n", glbParam.FILE_PARAMETERS ) ;

    get_full_path_to_soft_coded_values_file( (strcGlobalParameters*)&glbParam ) ;

    char cmdCopy[500] ;
    sprintf( cmdCopy, "cp %s %s", glbParam.Path_File_In, glbParam.Path_File_Out ) ;
    system(cmdCopy) ;

// NETCDF FILE STUFF
    int  ncid, ncid_L1_Data, ncid_L1_Data_MolData ;
    int  retval ;

    if ( ( retval = nc_open(glbParam.Path_File_In, NC_NOWRITE, &ncid) ) )
        ERR(retval);

    if ( ( retval = nc_inq_grp_ncid( (int)ncid, (const char*)"L1_Data", (int*)&ncid_L1_Data ) ) )
        ERR(retval);
    
    if ( ( retval = nc_inq_grp_ncid( (int)ncid_L1_Data, (const char*)"Molecular_Data", (int*)&ncid_L1_Data_MolData ) ) )
        ERR(retval);

    CNetCDF_Lidar   oNCL = CNetCDF_Lidar() ;

    oNCL.Read_GlbParameters( (int)ncid, (strcGlobalParameters*)&glbParam ) ;

    CDataLevel_2    *oDL2 = (CDataLevel_2*) new CDataLevel_2( (strcGlobalParameters*)&glbParam ) ;

    char reference_method_buf[128] = {0} ;
    ReadAnalysisParameter( (const char*)glbParam.FILE_PARAMETERS, "reference_method", "string", reference_method_buf, sizeof(reference_method_buf) ) ;
    oDL2->reference_method.assign(reference_method_buf) ;
	ReadAnalysisParameter( (const char*)glbParam.FILE_PARAMETERS, "heightRef_Inversion_Start_ASL", "double", (double*)&oDL2->heightRef_Inversion_Start_ASL ) ;
	ReadAnalysisParameter( (const char*)glbParam.FILE_PARAMETERS, "heightRef_Inversion_Stop_ASL" , "double", (double*)&oDL2->heightRef_Inversion_Stop_ASL  ) ;

    CMolecularData  *oMolData = (CMolecularData*) new CMolecularData  ( (strcGlobalParameters*)&glbParam  ) ;

    glbParam.evSel = -10 ; // TO GET THE PROFILES IN THE VERTICAL DIRECTION
    oMolData->Get_Mol_Data_L2( (strcGlobalParameters*)&glbParam, (CNetCDF_Lidar*)&oNCL, (int)ncid_L1_Data ) ;

    oNCL.Read_L0_data ( (int)ncid, (strcGlobalParameters*)&glbParam, oDL2->data_File_L0 ) ;
    // SINCE IN THE RAW LIDAR FILE THE SUMM OF ADC COUNTS OR THE PHOTON COUNTING IS STORED, THE AVERAGE IN THE ANALOG CHANNELS IS CARRIED OUT HERE
    for ( int e=0 ; e <glbParam.nEvents ; e++ )
        for ( int c=0 ; c <glbParam.nCh ; c++ )
            for ( int i=0 ; i <glbParam.nBins ; i++ )
                oDL2->data_File_L0[e][c][i] = (glbParam.DAQ_Type[c] == 0 && glbParam.nShots[c] > 0) ?
                                                (double)( oDL2->data_File_L0[e][c][i] / (double)glbParam.nShots[c] ) :
                                                (double)( oDL2->data_File_L0[e][c][i] ) ;

    double  ***pr_corr = nullptr ;
    int     dim_sizes[3] = { glbParam.nEvents, glbParam.nCh, glbParam.nBins } ;
    allocate_memory_matrix( (void*)&pr_corr, 3, dim_sizes, "double" ) ;

    double  **ovlp = nullptr;
    int id_var_ovlp ;
    if ( ( nc_inq_varid ( (int)ncid, "Overlap", (int*)&id_var_ovlp ) ) == NC_NOERR )
    {
        int dim_sizes_ovlp[2] = { glbParam.nCh, glbParam.nBins } ;
        allocate_memory_matrix( (void*)&ovlp, 2, dim_sizes_ovlp, "double" ) ;
        oNCL.Read_Overlap( (int)ncid, (strcGlobalParameters*)&glbParam, (int)id_var_ovlp, (double**)ovlp ) ;
    }

    double  **data_Noise = nullptr;
    int id_var_noise ;
    if ( ( nc_inq_varid ( (int)ncid, "Bkg_Noise", (int*)&id_var_noise ) ) == NC_NOERR )
    {
        int dim_sizes_noise[2] = { glbParam.nCh, glbParam.nBins } ;
        allocate_memory_matrix( (void*)&data_Noise, 2, dim_sizes_noise, "double" ) ;
        oNCL.Read_Bkg_Noise( (int)ncid, (strcGlobalParameters*)&glbParam, (int)id_var_noise, (double**)data_Noise ) ;
    }

    oDL2->oLOp->Lidar_Signals_Corrections( (strcGlobalParameters*)&glbParam, (CMolecularData*)oMolData, (double**)ovlp, (double**)data_Noise, 
                                            (double***)oDL2->data_File_L0, (double***)pr_corr ) ;

    oDL2->oLOp->Average_in_Time_Lidar_Profiles( (strcGlobalParameters*)&glbParam, (double***)pr_corr, (double***)oDL2->data_File_L2, 
                                                (int*)glbParam.Raw_Data_Start_Time, (int*)glbParam.Raw_Data_Stop_Time, 
                                                (int*)glbParam.Raw_Data_Start_Time_AVG, (int*)glbParam.Raw_Data_Stop_Time_AVG ) ;

    if ( glbParam.MonteCarlo_N_SigSet_Err >=1 )
        oDL2->oLOp->GetStandarError( (strcGlobalParameters*)&glbParam, (double***)pr_corr, 
                                     (double***)oDL2->data_File_L2, (double***)oDL2->data_File_L2_std ) ;

    // GLUING PROCEDURE (ONLY IF SET IN THE CONFIGURATION FILE) ----------------------------------------------------------------------------------------------
    // The automatic gluing method (EARLINET SCC Part 1, Section 2.3) is called if the MIN_TOGGLE_RATE_MHZ or MAX_TOGGLE_RATE_MHZ <0.
    // Error propagation according to Equation (16) is performed on oDL2->data_File_L2_std.
    // The previous manual method (Licel Manual count-rate thresholding) remains available by configuring MIN_TOGGLE_RATE_MHZ and MAX_TOGGLE_RATE_MHZ >0.
    // if ( (glbParam.MIN_TOGGLE_RATE_MHZ <0) || (glbParam.MAX_TOGGLE_RATE_MHZ <0 ) )
    if (
        ( (glbParam.MAX_TOGGLE_RATE_MHZ < 0) || (glbParam.MIN_TOGGLE_RATE_MHZ < 0) || (glbParam.MIN_TOGGLE_RATE_MHZ > glbParam.MAX_TOGGLE_RATE_MHZ)       ) &&
        ( ( glbParam.nIndxsToGlue_Low_AN == glbParam.nIndxsToGlue_High_PHO) && (glbParam.nIndxsToGlue_Low_AN > 0) && (glbParam.nIndxsToGlue_High_PHO > 0) )
       )
    {
        oDL2->oLOp->Gluing_Procedure_Automatic( (strcGlobalParameters*)&glbParam, (double***)oDL2->data_File_L2,
                                                0.9, 1, 2.0, 1.0, (double***)oDL2->data_File_L2_std ) ;
    }
    else if
        (
        ( (glbParam.MAX_TOGGLE_RATE_MHZ > 0) || (glbParam.MIN_TOGGLE_RATE_MHZ > 0) || (glbParam.MIN_TOGGLE_RATE_MHZ < glbParam.MAX_TOGGLE_RATE_MHZ)       ) &&
        ( ( glbParam.nIndxsToGlue_Low_AN == glbParam.nIndxsToGlue_High_PHO) && (glbParam.nIndxsToGlue_Low_AN > 0) && (glbParam.nIndxsToGlue_High_PHO > 0) )
        )
    {
        oDL2->oLOp->Gluing_Procedure( (strcGlobalParameters*)&glbParam, (double***)oDL2->data_File_L2 ) ;
    }
    // -------------------------------------------------------------------------------------------------------------------------------------------------------

    // SET THE MAXIMUN RANGES FOR THE AVERAGED SIGNALS.
    for ( int e=0 ; e <glbParam.nEventsAVG_L2 ; e++ )
    {
        glbParam.evSel = e ;
        for ( int c=0 ; c <glbParam.nCh ; c++ )
        {
            glbParam.chSel = c ;
            oDL2->oLOp->Find_Max_Mol_Range( (double*)oDL2->data_File_L2[e][c], (strcMolecularData*)&oMolData->dataMol, (strcGlobalParameters*)&glbParam, (int)oDL2->oLOp->avg_Points_Cloud_Mask );
        }
    }

    free_memory_matrix( (void*)&pr_corr, 3, dim_sizes ) ;
    free_memory_matrix( (void*)&oDL2->data_File_L0, 3, dim_sizes ) ;

    // COPYING THE CORRECTED, AVERAGED AND GLUED LIDAR SIGNALS TO THE oDL2->pr2 AND oDL2->pr (USED IN THE INVERSION)
    for ( int e=0 ; e <glbParam.nEventsAVG ; e++ )
    {
        for ( int c=0 ; c <glbParam.nCh ; c++ )
        {
            if ( (glbParam.DAQ_Type[c] == 0) || (glbParam.DAQ_Type[c] == 1) ) // IF THE CHANNEL c IS ANALOG OR PHOTON-COUNTING -->
            {
                for ( int i=0 ; i<glbParam.nBins ; i++ )
                {
                    oDL2->pr2[e][c][i] = (double)oDL2->data_File_L2[e][c][i] * pow(glbParam.r[i], 2) ;
                    oDL2->pr [e][c][i] = (double)oDL2->data_File_L2[e][c][i]                         ;
                }
            }
        }
    } // for ( int e=0 ; e <glbParam.nEventsAVG ; e++ )

    printf("\nDone\n") ;

                        if ( (retval = nc_close(ncid)) )
                            ERR(retval) ;

//----------------------------------------------------------------------------------------------------------------------------

    for ( int ch=0; ch<glbParam.nCh_to_process_L2; ch++)
    {
        glbParam.indxCh_to_process = ch ;
        oDL2->AERONET_Data_Preparation( (strcGlobalParameters*)&glbParam ) ;
    }
//* KNOWING THERE ARE AERONET DATA OR NOT, DEFINE THE SYNERGY DATASETS
    oDL2->AllocateMemory_L2( (strcGlobalParameters*)&glbParam ) ;

// INVERSION THROUGH ALL THE AVERAGED LIDAR PROFILES
    for ( int c =0 ; c <glbParam.nCh_to_process_L2 ; c++ )
    {
        glbParam.indxCh_to_process = c ; // indxCh_to_process: [0-(nCh_to_process_L2 -1)]
        printf( "\n\n\n ======================================= L2 Processing: %d nm =======================================", glbParam.iLambda[glbParam.indxWL_PDL2[glbParam.indxCh_to_process]] ) ;
        for ( int ch=0 ; ch<glbParam.nCh ; ch++ )
        {
            if ( glbParam.indxWL_PDL2[glbParam.indxCh_to_process] == ch )
            {
                glbParam.chSel = glbParam.indxWL_PDL2[glbParam.indxCh_to_process] ; // chSel: [0-(nch-1)]

                for ( int t=0 ; t <glbParam.nEventsAVG ; t++ )
                {
                    glbParam.evSel = t ;

                    time_t tt ;
                    char formatted_time_start[30], formatted_time_stop[30];
                    struct tm *utc_tm ;
                    tt = (time_t)glbParam.Raw_Data_Start_Time_AVG[t] ;
                    utc_tm = gmtime( (const time_t*)(&tt) ) ;
                    strftime(formatted_time_start, sizeof(formatted_time_start), "%H:%M:%S", utc_tm);
                    tt = (time_t)glbParam.Raw_Data_Stop_Time_AVG[t] ;
                    utc_tm = gmtime( (const time_t*)(&tt) ) ;
                    strftime(formatted_time_stop, sizeof(formatted_time_stop), "%H:%M:%S", utc_tm);

                    const char *color_wl = "\033[0m";
                    if (glbParam.iLambda[glbParam.chSel] < 400)
                        color_wl = "\033[34m"; // Blue (< 400 nm)
                    else if (glbParam.iLambda[glbParam.chSel] <= 800)
                        color_wl = "\033[32m"; // Green (400 - 800 nm)
                    else
                        color_wl = "\033[31m"; // Red (> 800 nm)
                    printf("\n\n--------------------------------------------------------------------------------------------------------------\n") ;
                    printf("\n%sInverting:\t Event indx/max_indx: %d/%d (%s - %s UTC) \t Channel: %d \t Wavelenght: %d nm \t Zenith: %lf\033[0m", color_wl, t, (glbParam.nEventsAVG-1) , formatted_time_start, formatted_time_stop, glbParam.chSel, glbParam.iLambda[glbParam.chSel], oMolData->dataMol.zenith ) ;

                    printf("\n") ;
                    oDL2->dzr = oMolData->dataMol.dzr ;

                    oDL2->Elastic_Optical_Retrieval( (strcGlobalParameters*)&glbParam, (strcMolecularData*)&oMolData->dataMol ) ;
                    // if ( glbParam.indxWL_Raman >=0  ) 
                    // {
                    //     oDL2->Raman_Inversion ( (strcGlobalParameters*)&glbParam, (strcMolecularData*)&oMolData->dataMol ) ;
                    // }
                } // for ( int t=0 ; t <glbParam.nEventsAVG ; t++ )
            } // if ( glbParam.indxWL_PDL2[glbParam.indxCh_to_process] == ch )
        } // for ( int ch=0 ; ch<glbParam.nCh ; ch++ )
    } // for ( int c =0 ; c <glbParam.nCh_to_process_L2 ; c++)

    printf("\n\n\t \033[34m Lidar Analisys PDL2 Done\033[0m\n\n") ;  // BLUE
    printf( "\n\n\033[32mSaving the NetCDF file\033[0m %s\n", glbParam.Path_File_Out ) ;  // GREEN

    if ( glbParam.MonteCarlo_N_SigSet_Err >= 1 )
        oNCL.Save_LALINET_NCDF_PDL2( (char*)glbParam.Path_File_Out, (strcGlobalParameters*)&glbParam, (CDataLevel_2*)oDL2, (CMolecularData*)oMolData, (strcErrorSignalSet*)&oDL2->errSigSet ) ;
    else
        oNCL.Save_LALINET_NCDF_PDL2( (char*)glbParam.Path_File_Out, (strcGlobalParameters*)&glbParam, (CDataLevel_2*)oDL2, (CMolecularData*)oMolData ) ;
    
    // ADD AERONET DATA GROUP
    printf("\n\033[32m====================> ADDING AERONET DATA GROUP TO THE NETCDF OUTPUT FILE <====================\033[0m\n") ;
    if ( strcmp( oDL2->aeronet_file, "NOT_FOUND") !=0 )
        oNCL.Add_AERONET_to_NETCDF( (char*)glbParam.Path_File_Out, (strcGlobalParameters*)&glbParam, (CDataLevel_2*)oDL2 ) ;

    // ADD ANGSTROM PROFILES IF MORE THAN 1 WAVELENGTH WERE PROCESSED
    if ( glbParam.nCh_to_process >= 2 )
    {
        int retAngs = oDL2->AngstromProfiles( (strcGlobalParameters*)&glbParam ) ;
        if (retAngs == 0)
        {
            printf("\n\033[32m====================> ADDING ANGSTROM PROFILES TO THE NETCDF OUTPUT FILE <====================\033[0m\n") ;
            oNCL.Add_Angstrom_to_NETCDF( (char*)glbParam.Path_File_Out, (strcGlobalParameters*)&glbParam, (CDataLevel_2*)oDL2 ) ;
        }
    }

    printf("\n\n\033[34m---- lidarAnalisys_PDL2 (END) -----------------------------------------------------------------------------\033[0m\n\n") ; // BLUE
	return 0 ;
}