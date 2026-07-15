#!/usr/bin/env python3
"""
Refactored script to read and plot data from NetCDF files based on prompt_plot_LPP.md.

Usage:
    python plot_LPP.py <path_to_netcdf_file> <output_dir>
"""

import sys
import argparse
from pathlib import Path
import netCDF4 as nc
import numpy as np
import matplotlib.pyplot as plt
import matplotlib.dates as mdates
from datetime import datetime, timezone
import re


def check_group_exists(dataset, group_name):
    """Check if a group exists in the NetCDF dataset."""
    try:
        return group_name in dataset.groups
    except AttributeError:
        return False


def check_variable_exists(group, variable_name):
    """Check if a variable exists in a NetCDF group."""
    try:
        return variable_name in group.variables
    except AttributeError:
        return False


def unix_to_datetime(unix_times):
    """Convert Unix timestamp(s) to UTC datetime object(s)."""
    if isinstance(unix_times, (list, np.ndarray)):
        return np.array([datetime.fromtimestamp(t, tz=timezone.utc) for t in unix_times])
    else:
        return datetime.fromtimestamp(unix_times, tz=timezone.utc)


def get_wavelength_color(wavelength_str):
    """Return color (blue/green/red/black) based on wavelength."""
    try:
        w = float(wavelength_str)
    except (ValueError, TypeError):
        # Try extracting numbers from string
        match = re.search(r'(\d+)', str(wavelength_str))
        if match:
            w = float(match.group(1))
        else:
            return 'black'
    
    if abs(w - 355.0) <= 20.0:
        return 'blue'
    elif abs(w - 532.0) <= 20.0:
        return 'green'
    elif abs(w - 1064.0) <= 20.0:
        return 'red'
    else:
        return 'black'


def format_utc_time(unix_time):
    """Convert unix timestamp to formatted UTC time string."""
    return unix_to_datetime(unix_time).strftime('%Y-%m-%d %H:%M:%S')


def get_file_date_prefix(unix_time):
    """Get YYYYMMDD date prefix from unix time."""
    return unix_to_datetime(unix_time).strftime('%Y%m%d')


def plot_layer_mask(dataset, output_dir):
    """Plot Layer Mask (L1 colormap)."""
    if not check_group_exists(dataset, 'L1_Data'):
        print("Group 'L1_Data' not found. Skipping Layer Mask plot.")
        return

    l1_group = dataset.groups['L1_Data']
    
    required_vars = ['Layer_Mask', 'Start_Time_AVG_L1', 'Stop_Time_AVG_L1', 'range']
    for v in required_vars:
        if not check_variable_exists(l1_group, v):
            print(f"Required variable '{v}' not found in L1_Data. Skipping Layer Mask plot.")
            return

    layer_mask = l1_group.variables['Layer_Mask'][:]
    start_times = l1_group.variables['Start_Time_AVG_L1'][:]
    stop_times = l1_group.variables['Stop_Time_AVG_L1'][:]
    range_data = l1_group.variables['range'][:]

    # Calculate x-axis mean time and convert to UTC
    mean_times = (start_times + stop_times) / 2.0
    time_datetime = unix_to_datetime(mean_times)

    # Get wavelength for title
    wavelength = "Unknown"
    channel_idx = 0
    if hasattr(l1_group, 'indxChannel_for_Layer_Mask'):
        try:
            channel_idx = int(getattr(l1_group, 'indxChannel_for_Layer_Mask'))
        except (ValueError, TypeError):
            pass

    if 'Wavelengths' in l1_group.variables:
        w_var = l1_group.variables['Wavelengths'][:]
        if channel_idx < len(w_var):
            wavelength = str(w_var[channel_idx])
    elif 'Wavelengths' in dataset.variables:
        w_var = dataset.variables['Wavelengths'][:]
        if channel_idx < len(w_var):
            wavelength = str(w_var[channel_idx])
            
    if isinstance(wavelength, bytes) or hasattr(wavelength, 'decode'):
        wavelength = wavelength.decode('utf-8')

    # Create figure
    fig, ax = plt.subplots(figsize=(10, 6))

    # Transpose layer_mask to have time on x-axis and range on y-axis
    # Use ListedColormap: Clear sky (0) is light sky blue/white, cloud (1) is dark blue
    from matplotlib.colors import ListedColormap
    custom_cmap = ListedColormap(['#f7fbff', '#08306b'])
    
    im = ax.pcolormesh(time_datetime, range_data, layer_mask.T, cmap=custom_cmap, vmin=0, vmax=1, shading='auto')

    # Find channel index for the slice
    l2_channel_idx = None
    if 'L2_Data' in dataset.groups:
        l2_group = dataset.groups['L2_Data']
        if 'indxChannel_for_Layer_Mask' in l2_group.variables:
            l2_channel_idx = int(l2_group.variables['indxChannel_for_Layer_Mask'][0])
        elif hasattr(l2_group, 'indxChannel_for_Layer_Mask'):
            l2_channel_idx = int(getattr(l2_group, 'indxChannel_for_Layer_Mask'))
            
    if l2_channel_idx is None:
        l2_channel_idx = channel_idx

    # Plot maximum range for each profile
    if 'MaxRangeAnalysis' in l1_group.variables:
        max_range_data = l1_group.variables['MaxRangeAnalysis'][:]
        if l2_channel_idx < max_range_data.shape[1]:
            ax.plot(time_datetime, max_range_data[:, l2_channel_idx], 'r-', label='Max. range')
            ax.legend(loc='upper right')

    if len(time_datetime) <= 1:
        ax.text(0.5, 0.5, "No colormap is produce since there is only one profile to plot.", 
                transform=ax.transAxes, fontsize=12, color='red', alpha=0.8, ha='center', va='center', fontweight='bold')

    # Labels and Limits
    ax.set_xlabel('Time (UTC)', fontsize=11, fontweight='bold')
    ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
    ax.set_ylim(0, min(20000, np.max(range_data)))

    # Title with two rows
    t_start_str = format_utc_time(start_times[0])
    t_stop_str = format_utc_time(stop_times[-1])
    title = f"Layer Mask (L1) @ {wavelength} nm \nStart time: {t_start_str} - Stop time: {t_stop_str} UTC"
    ax.set_title(title, fontsize=12, fontweight='bold')

    # Format Date/Time on X axis
    ax.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M:%S'))
    ax.xaxis.set_major_locator(mdates.AutoDateLocator())
    plt.setp(ax.xaxis.get_majorticklabels(), rotation=30, ha='right')

    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)

    # Colorbar
    cbar = plt.colorbar(im, ax=ax, ticks=[0, 1])
    cbar.ax.set_yticklabels(['Clear Sky', 'Layer'])
    cbar.set_label('Layer Mask Status', fontweight='bold')

    plt.tight_layout()
    
    # Save Plot
    date_prefix = get_file_date_prefix(start_times[0])
    out_file = Path(output_dir) / f"{date_prefix}_Layer_Mask.png"
    plt.savefig(out_file, dpi=300, bbox_inches='tight')
    print(f"Saved Layer Mask plot: {out_file}")
    plt.close(fig)


def plot_raw_lidar_data_l1(dataset, output_dir):
    """Plot Raw Lidar Data L1 (L1 colormap)."""
    if not check_group_exists(dataset, 'L1_Data'):
        print("Group 'L1_Data' not found. Skipping Raw Lidar Data L1 plot.")
        return

    l1_group = dataset.groups['L1_Data']
    
    required_vars = ['Raw_Lidar_Data_L1', 'Start_Time_AVG_L1', 'Stop_Time_AVG_L1', 'range']
    for v in required_vars:
        if not check_variable_exists(l1_group, v):
            print(f"Required variable '{v}' not found in L1_Data. Skipping Raw Lidar Data L1 plot.")
            return

    raw_data = l1_group.variables['Raw_Lidar_Data_L1'][:]
    start_times = l1_group.variables['Start_Time_AVG_L1'][:]
    stop_times = l1_group.variables['Stop_Time_AVG_L1'][:]
    range_data = l1_group.variables['range'][:]

    # Calculate x-axis mean time and convert to UTC
    mean_times = (start_times + stop_times) / 2.0
    time_datetime = unix_to_datetime(mean_times)

    # Wavelength and Channel Index
    wavelength = "Unknown"
    channel_idx = 0
    for attr in ['indxChannel_for_Raw_Lidar_Data_L1', 'indxChannel_for_Layer_Mask', 'indxChannel_for_Cloud_Mask']:
        if hasattr(l1_group, attr):
            try:
                channel_idx = int(getattr(l1_group, attr))
                break
            except (ValueError, TypeError):
                pass

    if 'Wavelengths' in dataset.variables:
        w_var = dataset.variables['Wavelengths'][:]
        if channel_idx < len(w_var):
            wavelength = str(w_var[channel_idx])
    elif 'Wavelengths' in l1_group.variables:
        w_var = l1_group.variables['Wavelengths'][:]
        if channel_idx < len(w_var):
            wavelength = str(w_var[channel_idx])

    if isinstance(wavelength, bytes) or hasattr(wavelength, 'decode'):
        wavelength = wavelength.decode('utf-8')

    # Slice at channel_idx
    # dimensions are usually (time_avg_L1, channels, range)
    if raw_data.ndim == 3:
        sliced_data = raw_data[:, channel_idx, :]
    else:
        sliced_data = raw_data

    # Range-correct the raw L1 signal (multiply by range squared)
    range_sq = np.square(np.asarray(range_data, dtype=float))
    sliced_data = np.asarray(sliced_data, dtype=float) * range_sq[np.newaxis, :]

    # Create figure
    fig, ax = plt.subplots(figsize=(10, 6))

    # Robust scaling for colormap limits (between 5th and 95th percentile)
    mask_range = (range_data >= 0) & (range_data <= 20000)
    data_subset = sliced_data[:, mask_range]
    
    # Convert MaskedArray to filled array with NaNs to avoid UserWarning and incorrect scaling
    data_to_scale = np.asanyarray(data_subset)
    if hasattr(data_to_scale, 'filled'):
        data_to_scale = data_to_scale.filled(np.nan)
        
    v_min = np.nanpercentile(data_to_scale, 5) if data_to_scale.size > 0 else None
    v_max = np.nanpercentile(data_to_scale, 95) if data_to_scale.size > 0 else None

    im = ax.pcolormesh(time_datetime, range_data, sliced_data.T, cmap='jet', vmin=v_min, vmax=v_max, shading='auto')

    if len(time_datetime) <= 1:
        ax.text(0.5, 0.5, "No colormap is produce since there is only one profile to plot.", 
                transform=ax.transAxes, fontsize=12, color='red', alpha=0.8, ha='center', va='center', fontweight='bold')

    # Labels and Limits
    ax.set_xlabel('Time (UTC)', fontsize=11, fontweight='bold')
    ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
    ax.set_ylim(0, min(20000, np.max(range_data)))

    # Title with two rows
    t_start_str = format_utc_time(start_times[0])
    t_stop_str = format_utc_time(stop_times[-1])
    title = f"Range Corrected Lidar Signals (L1) @ {wavelength} nm\nStart time: {t_start_str} - Stop time: {t_stop_str} UTC"
    ax.set_title(title, fontsize=12, fontweight='bold')

    # Format Date/Time on X axis
    ax.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M:%S'))
    ax.xaxis.set_major_locator(mdates.AutoDateLocator())
    plt.setp(ax.xaxis.get_majorticklabels(), rotation=30, ha='right')

    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
    plt.colorbar(im, ax=ax, label='Raw Lidar Signal')

    plt.tight_layout()
    
    # Save Plot
    date_prefix = get_file_date_prefix(start_times[0])
    out_file = Path(output_dir) / f"{date_prefix}_Range_Corrected_Lidar_Signal_L1.png"
    plt.savefig(out_file, dpi=300, bbox_inches='tight')
    print(f"Saved Raw Lidar Data L1 plot: {out_file}")
    plt.close(fig)


def plot_range_corrected_lidar_signal_l2(dataset, output_dir):
    """Plot Range Corrected Lidar Signal L2 (L2 colormap)."""
    if not check_group_exists(dataset, 'L2_Data'):
        print("Group 'L2_Data' not found. Skipping Range Corrected Lidar Signal L2 plot.")
        return

    l2_group = dataset.groups['L2_Data']
    
    required_vars = ['Range_Corrected_Lidar_Signal_L2', 'Start_Time_AVG_L2', 'Stop_Time_AVG_L2', 'range']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            print(f"Required variable '{v}' not found in L2_Data. Skipping L2 signal plot.")
            return

    signal_data = l2_group.variables['Range_Corrected_Lidar_Signal_L2'][:]
    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    range_data = l2_group.variables['range'][:]

    # Calculate x-axis mean time and convert to UTC
    mean_times = (start_times + stop_times) / 2.0
    time_datetime = unix_to_datetime(mean_times)

    # Wavelength and Channel Index
    wavelength = "Unknown"
    channel_idx = 0
    if hasattr(l2_group, 'indxChannel_for_Fernald_inv'):
        try:
            channel_idx = int(getattr(l2_group, 'indxChannel_for_Fernald_inv'))
        except (ValueError, TypeError):
            pass

    if 'Wavelengths' in dataset.variables:
        w_var = dataset.variables['Wavelengths'][:]
        if channel_idx < len(w_var):
            wavelength = str(w_var[channel_idx])
    elif 'Wavelengths' in l2_group.variables:
        w_var = l2_group.variables['Wavelengths'][:]
        if channel_idx < len(w_var):
            wavelength = str(w_var[channel_idx])

    if isinstance(wavelength, bytes) or hasattr(wavelength, 'decode'):
        wavelength = wavelength.decode('utf-8')

    # Slice at channel_idx
    if signal_data.ndim == 3:
        sliced_data = signal_data[:, channel_idx, :]
    else:
        sliced_data = signal_data

    # Create figure
    fig, ax = plt.subplots(figsize=(10, 6))

    # Robust scaling for colormap limits (between 5th and 95th percentile)
    mask_range = (range_data >= 0) & (range_data <= 20000)
    data_subset = sliced_data[:, mask_range]
    
    # Convert MaskedArray to filled array with NaNs to avoid UserWarning and incorrect scaling
    data_to_scale = np.asanyarray(data_subset)
    if hasattr(data_to_scale, 'filled'):
        data_to_scale = data_to_scale.filled(np.nan)
        
    v_min = np.nanpercentile(data_to_scale, 5) if data_to_scale.size > 0 else None
    v_max = np.nanpercentile(data_to_scale, 95) if data_to_scale.size > 0 else None

    im = ax.pcolormesh(time_datetime, range_data, sliced_data.T, cmap='jet', vmin=v_min, vmax=v_max, shading='auto')

    if len(time_datetime) <= 1:
        ax.text(0.5, 0.5, "No colormap is produce since there is only one profile to plot.", 
                transform=ax.transAxes, fontsize=12, color='red', alpha=0.8, ha='center', va='center', fontweight='bold')

    # Labels and Limits
    ax.set_xlabel('Time (UTC)', fontsize=11, fontweight='bold')
    ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
    ax.set_ylim(0, min(20000, np.max(range_data)))

    # Title with two rows
    t_start_str = format_utc_time(start_times[0])
    t_stop_str = format_utc_time(stop_times[-1])
    title = f"Range Corrected Lidar Signal (L2) @ {wavelength} nm\nStart time: {t_start_str} - Stop time: {t_stop_str} UTC"
    ax.set_title(title, fontsize=12, fontweight='bold')

    # Format Date/Time on X axis
    ax.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M:%S'))
    ax.xaxis.set_major_locator(mdates.AutoDateLocator())
    plt.setp(ax.xaxis.get_majorticklabels(), rotation=30, ha='right')

    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
    plt.colorbar(im, ax=ax, label='Range Corrected Lidar Signal')

    plt.tight_layout()
    
    # Save Plot
    date_prefix = get_file_date_prefix(start_times[0])
    out_file = Path(output_dir) / f"{date_prefix}_Range_Corrected_Lidar_Signal_L2.png"
    plt.savefig(out_file, dpi=300, bbox_inches='tight')
    print(f"Saved L2 Range Corrected Lidar Signal plot: {out_file}")
    plt.close(fig)


def plot_angstrom_exponent(dataset, output_dir):
    """Plot Angstrom Exponent vs Range."""
    if not check_group_exists(dataset, 'L2_Data'):
        print("Group 'L2_Data' not found. Skipping Angstrom Exponent plot.")
        return

    l2_group = dataset.groups['L2_Data']
    
    required_vars = ['AngstromExp_355nm_532nm', 'Start_Time_AVG_L2', 'Stop_Time_AVG_L2', 'range']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            print(f"Required variable '{v}' not found in L2_Data. Skipping Angstrom Exponent plot.")
            return

    angstrom_data = l2_group.variables['AngstromExp_355nm_532nm'][:]
    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    range_data = l2_group.variables['range'][:]

    fig, ax = plt.subplots(figsize=(8, 10))

    # Plot only the middle profile
    num_profiles = angstrom_data.shape[0]
    mid_profile_idx = num_profiles // 2
    profile_data = angstrom_data[mid_profile_idx, :]

    ax.plot(profile_data, range_data, color='purple', linewidth=1.5)

    ax.set_xlabel('Angstrom Exponent 355-532 nm', fontsize=11, fontweight='bold')
    ax.set_ylabel('Range (m)', fontsize=11, fontweight='bold')
    
    ax.set_xlim(-5, 5)
    ax.set_ylim(0, 7000)

    # Title
    t_start_str = format_utc_time(start_times[mid_profile_idx])
    t_stop_str = format_utc_time(stop_times[mid_profile_idx])
    title = f"Angstrom Exponent 355-532 nm\n{t_start_str} - {t_stop_str} UTC"
    ax.set_title(title, fontsize=12, fontweight='bold')

    # Draw grid and vertical line at x=0 (black and thicker)
    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
    ax.axvline(0, color='black', linestyle='-', linewidth=1.5)

    plt.tight_layout()

    # Save Plot
    date_prefix = get_file_date_prefix(start_times[0])
    out_file = Path(output_dir) / f"{date_prefix}_Angstrom_Exponent_355_532nm.png"
    plt.savefig(out_file, dpi=300, bbox_inches='tight')
    print(f"Saved Angstrom Exponent plot: {out_file}")
    plt.close(fig)


def plot_center_of_mass(dataset, output_dir):
    """Plot Center of Mass vs Time."""
    if not check_group_exists(dataset, 'L2_Data'):
        print("Group 'L2_Data' not found. Skipping Center of Mass plot.")
        return

    l2_group = dataset.groups['L2_Data']
    
    required_vars = ['Center_of_Mass', 'Start_Time_AVG_L2', 'Stop_Time_AVG_L2']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            print(f"Required variable '{v}' not found in L2_Data. Skipping Center of Mass plot.")
            return

    cofm_data = l2_group.variables['Center_of_Mass'][:]
    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]

    mean_times = (start_times + stop_times) / 2.0
    time_datetime = unix_to_datetime(mean_times)

    fig, ax = plt.subplots(figsize=(10, 6))

    # Plot as line with markers
    ax.plot(time_datetime, cofm_data, color='brown', marker='o', linestyle='-', linewidth=1.5, label='Center of Mass')

    ax.set_xlabel('Time (UTC)', fontsize=11, fontweight='bold')
    ax.set_ylabel('Center of Mass', fontsize=11, fontweight='bold')

    # Title
    t_start_str = format_utc_time(start_times[0])
    t_stop_str = format_utc_time(stop_times[-1])
    title = f"Center of Mass @ 532 nm\n{t_start_str} - {t_stop_str} UTC"
    ax.set_title(title, fontsize=12, fontweight='bold')

    # X axis formatting
    ax.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M:%S'))
    ax.xaxis.set_major_locator(mdates.AutoDateLocator())
    plt.setp(ax.xaxis.get_majorticklabels(), rotation=30, ha='right')

    ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
    ax.set_ylim(bottom=0)
    
    plt.tight_layout()

    # Save Plot
    date_prefix = get_file_date_prefix(start_times[0])
    out_file = Path(output_dir) / f"{date_prefix}_Center_of_Mass.png"
    plt.savefig(out_file, dpi=300, bbox_inches='tight')
    print(f"Saved Center of Mass plot: {out_file}")
    plt.close(fig)


def plot_aeronet_vs_lidar_and_angstrom(dataset, output_dir):
    """Plot AERONET vs LIDAR synergy parameters (AOD, LR, Angstrom Exponent)."""
    if not check_group_exists(dataset, 'L2_Data'):
        return

    l2_group = dataset.groups['L2_Data']
    if 'AERONET_Data' not in l2_group.groups or 'LIDAR_AERONET_synergy' not in l2_group.groups:
        print("Note: AERONET_Data or LIDAR_AERONET_synergy group not found. Skipping synergy plots.")
        return

    aeronet_group = l2_group.groups['AERONET_Data']
    synergy_group = l2_group.groups['LIDAR_AERONET_synergy']

    required_vars = ['Start_Time_AVG_L2', 'Stop_Time_AVG_L2']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            print(f"Required variable '{v}' not found in L2_Data. Skipping synergy plots.")
            return

    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    mean_times = (start_times + stop_times) / 2.0
    time_datetime = unix_to_datetime(mean_times)

    # Find AERONET AOD variables
    aeronet_aod_vars = [v for v in aeronet_group.variables.keys() if v.startswith('AERONET_AOD_') and v.endswith('nm_at_LidarTime')]

    for var_name in aeronet_aod_vars:
        # Extract X (wavelength) from AERONET_AOD_<X>nm_at_LidarTime
        match = re.match(r'AERONET_AOD_(\d+\.?\d*)nm_at_LidarTime', var_name)
        if not match:
            continue
        wl_str = match.group(1)
        wl_val = float(wl_str)

        # Look for the other matching variables
        lidar_aod_var = f"AOD_Lidar_{wl_str}nm_vs_AERONET"
        lr_inv_var = f"LR_inv_{wl_str}nm"

        # Check if they exist in synergy_group
        if not check_variable_exists(synergy_group, lidar_aod_var) or not check_variable_exists(synergy_group, lr_inv_var):
            print(f"Missing synergy variables for wavelength {wl_str}nm. Skipping.")
            continue

        # Look for Angstrom Exponent variable where wl_val is inside limits
        angstrom_var = None
        angstrom_limits = None
        for v in aeronet_group.variables.keys():
            m = re.match(r'AERONET_Angs_(\d+\.?\d*)-(\d+\.?\d*)nm_at_LidarTime', v)
            if m:
                low, high = float(m.group(1)), float(m.group(2))
                if low <= wl_val <= high:
                    angstrom_var = v
                    angstrom_limits = (m.group(1), m.group(2))
                    break

        if not angstrom_var:
            print(f"Could not find matching Angstrom Exponent variable for wavelength {wl_val}nm. Skipping.")
            continue

        # Load data
        aeronet_aod = aeronet_group.variables[var_name][:]
        lidar_aod = synergy_group.variables[lidar_aod_var][:]
        lr_inv = synergy_group.variables[lr_inv_var][:]
        angstrom_exp = aeronet_group.variables[angstrom_var][:]

        # Filter out negative values
        # We only keep points where the specific variable is positive/non-negative
        ae_mask = aeronet_aod >= 0
        l_mask = lidar_aod >= 0
        lr_mask = lr_inv >= 0
        ang_mask = angstrom_exp >= 0

        # Colors based on wavelength
        primary_color = get_wavelength_color(wl_val)
        
        # Figure with 3 rows x 1 column
        fig, axes = plt.subplots(3, 1, figsize=(10, 12), sharex=True)

        # ---------------- Figure 1: AODs ----------------
        axes[0].scatter(time_datetime[ae_mask], aeronet_aod[ae_mask], color=primary_color, marker='o', label=f'AERONET AOD @ {wl_str} nm')
        # Use cross marker + different shade/color or marker styling to distinguish
        axes[0].scatter(time_datetime[l_mask], lidar_aod[l_mask], color='orange' if primary_color == 'blue' else 'cyan', marker='x', s=60, label=f'Lidar AOD @ {wl_str} nm')
        axes[0].grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
        axes[0].set_ylabel(f'AOD at {wl_str} nm [dimensionless]', fontsize=10, fontweight='bold')
        axes[0].legend(loc='best')
        
        # Limit y-lim axis between 0 and 50% higher than the maximum value
        max_val = 0.0
        if aeronet_aod[ae_mask].size > 0:
            max_val = max(max_val, np.max(aeronet_aod[ae_mask]))
        if lidar_aod[l_mask].size > 0:
            max_val = max(max_val, np.max(lidar_aod[l_mask]))
        if max_val > 0:
            axes[0].set_ylim(0, max_val * 1.5)
        else:
            axes[0].set_ylim(0, 1.0) # Fallback if no valid data
        
        t_start_str = format_utc_time(start_times[0])
        t_stop_str = format_utc_time(stop_times[-1])
        axes[0].set_title(f"AERONET AOD vs Lidar AOD at {wl_str} nm\nStart time: {t_start_str} - Stop time: {t_stop_str} UTC", fontsize=11, fontweight='bold')

        # ---------------- Figure 2: LR ----------------
        axes[1].scatter(time_datetime[lr_mask], lr_inv[lr_mask], color=primary_color, marker='D', label=f'LR @ {wl_str} nm')
        axes[1].grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
        axes[1].set_ylabel(f'LR @ {wl_str} nm', fontsize=10, fontweight='bold')
        axes[1].legend(loc='best')
        axes[1].set_ylim(0, 100)

        # ---------------- Figure 3: Angstrom Exponent ----------------
        axes[2].scatter(time_datetime[ang_mask], angstrom_exp[ang_mask], color='purple', marker='s', label=f'Angstrom Exp {angstrom_limits[0]}-{angstrom_limits[1]} nm')
        axes[2].grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
        axes[2].set_ylabel(f'Angstrom Exponent at {angstrom_limits[0]}-{angstrom_limits[1]} nm [dimensionless]', fontsize=10, fontweight='bold')
        axes[2].legend(loc='best')
        axes[2].set_ylim(0, 2)

        # X axis formatting (shared across subplots via sharex)
        axes[2].set_xlabel('Time (UTC)', fontsize=11, fontweight='bold')
        axes[2].xaxis.set_major_formatter(mdates.DateFormatter('%H:%M:%S'))
        axes[2].xaxis.set_major_locator(mdates.AutoDateLocator())
        plt.setp(axes[2].xaxis.get_majorticklabels(), rotation=30, ha='right')

        plt.tight_layout()

        # Save Plot
        date_prefix = get_file_date_prefix(start_times[0])
        out_file = Path(output_dir) / f"{date_prefix}_AERONET_vs_LIDAR_AOD_{wl_str}nm_LRs_Sinergy_Angstrom_Exponent_{angstrom_limits[0]}-{angstrom_limits[1]}_at_LidarTime.png"
        plt.savefig(out_file, dpi=300, bbox_inches='tight')
        print(f"Saved synergy plot: {out_file}")
        plt.close(fig)


def plot_aerosol_backscatter_synergy_colormap(dataset, output_dir):
    """Plot Aerosol Backscatter (from the synergy) colormap."""
    if not check_group_exists(dataset, 'L2_Data'):
        return

    l2_group = dataset.groups['L2_Data']
    if 'LIDAR_AERONET_synergy' not in l2_group.groups:
        return

    synergy_group = l2_group.groups['LIDAR_AERONET_synergy']

    required_vars = ['Start_Time_AVG_L2', 'Stop_Time_AVG_L2', 'range']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            return

    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    range_data = l2_group.variables['range'][:]
    mean_times = (start_times + stop_times) / 2.0
    time_datetime = unix_to_datetime(mean_times)

    # Find backscatter synergy variables
    backscatter_vars = [v for v in synergy_group.variables.keys() if v.startswith('Aerosol_Backscatter_') and v.endswith('_synergy')]

    for var_name in backscatter_vars:
        # Extract XXX wavelength
        match = re.match(r'Aerosol_Backscatter_(\d+\.?\d*)nm_synergy', var_name)
        if not match:
            continue
        wl_str = match.group(1)

        data = synergy_group.variables[var_name][:]

        fig, ax = plt.subplots(figsize=(10, 6))

        # Robust scaling
        mask_range = (range_data >= 0) & (range_data <= 20000)
        data_subset = data[:, mask_range]
        
        # Convert MaskedArray to filled array with NaNs to avoid UserWarning and incorrect scaling
        data_to_scale = np.asanyarray(data_subset)
        if hasattr(data_to_scale, 'filled'):
            data_to_scale = data_to_scale.filled(np.nan)
            
        v_min = np.nanpercentile(data_to_scale, 5) if data_to_scale.size > 0 else None
        v_max = np.nanpercentile(data_to_scale, 95) if data_to_scale.size > 0 else None

        im = ax.pcolormesh(time_datetime, range_data, data.T, cmap='jet', vmin=v_min, vmax=v_max, shading='auto')

        if len(time_datetime) <= 1:
            ax.text(0.5, 0.5, "No colormap is produce since there is only one profile to plot.", 
                    transform=ax.transAxes, fontsize=12, color='red', alpha=0.8, ha='center', va='center', fontweight='bold')

        ax.set_xlabel('Time (UTC)', fontsize=11, fontweight='bold')
        ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
        ax.set_ylim(0, min(20000, np.max(range_data)))

        # Title
        t_start_str = format_utc_time(start_times[0])
        t_stop_str = format_utc_time(stop_times[-1])
        title = f"Aerosol Backscatter @ {wl_str} nm\nStart time: {t_start_str} - Stop time: {t_stop_str} UTC"
        ax.set_title(title, fontsize=12, fontweight='bold')

        # X axis formatting
        ax.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M:%S'))
        ax.xaxis.set_major_locator(mdates.AutoDateLocator())
        plt.setp(ax.xaxis.get_majorticklabels(), rotation=30, ha='right')

        ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)
        plt.colorbar(im, ax=ax, label='Backscatter Coefficient [1/m/sr]')

        plt.tight_layout()

        # Save Plot
        date_prefix = get_file_date_prefix(start_times[0])
        out_file = Path(output_dir) / f"{date_prefix}_Aerosol_Backscatter_{wl_str}nm_synergy_ColorMap.png"
        plt.savefig(out_file, dpi=300, bbox_inches='tight')
        print(f"Saved synergy backscatter colormap plot: {out_file}")
        plt.close(fig)


def plot_aerosol_backscatter_synergy_2d(dataset, output_dir):
    """Plot Aerosol Backscatter (from the synergy) 2D profile."""
    if not check_group_exists(dataset, 'L2_Data'):
        return

    l2_group = dataset.groups['L2_Data']
    if 'LIDAR_AERONET_synergy' not in l2_group.groups:
        return

    synergy_group = l2_group.groups['LIDAR_AERONET_synergy']

    required_vars = ['Start_Time_AVG_L2', 'Stop_Time_AVG_L2', 'range']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            return

    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    range_data = l2_group.variables['range'][:]

    # Find backscatter synergy variables
    backscatter_vars = [v for v in synergy_group.variables.keys() if v.startswith('Aerosol_Backscatter_') and v.endswith('_synergy')]

    for var_name in backscatter_vars:
        # Extract XXX wavelength
        match = re.match(r'Aerosol_Backscatter_(\d+\.?\d*)nm_synergy', var_name)
        if not match:
            continue
        wl_str = match.group(1)
        wl_val = float(wl_str)

        data = synergy_group.variables[var_name][:]

        # Slice at the middle point in time
        mid_idx = len(start_times) // 2
        profile_data = data[mid_idx, :]

        fig, ax = plt.subplots(figsize=(8, 10))

        # Wavelength color
        plot_color = get_wavelength_color(wl_val)

        # Plot profile vs range (x-axis: backscatter, y-axis: range)
        ax.plot(profile_data, range_data, color=plot_color, linewidth=1.5)

        ax.set_xlabel('Aerosol Backscatter profile [1/m/sr]', fontsize=11, fontweight='bold')
        ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
        ax.set_ylim(0, min(20000, np.max(range_data)))

        # Title
        t_start_str = format_utc_time(start_times[mid_idx])
        t_stop_str = format_utc_time(stop_times[mid_idx])
        title = f"Aerosol Backscatter @ {wl_str} nm\n{t_start_str} - {t_stop_str} UTC"
        ax.set_title(title, fontsize=12, fontweight='bold')

        ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)

        # Robust scaling for X axis (within 20000m range)
        mask = (range_data >= 0) & (range_data <= 20000)
        profile_subset = profile_data[mask]
        if profile_subset.size > 0:
            # Convert MaskedArray to filled array with NaNs to avoid UserWarning and incorrect scaling
            data_to_scale = np.asanyarray(profile_subset)
            if hasattr(data_to_scale, 'filled'):
                data_to_scale = data_to_scale.filled(np.nan)
                
            v_min = np.nanpercentile(data_to_scale, 1)
            v_max = np.nanpercentile(data_to_scale, 99)
            padding = (v_max - v_min) * 0.1 if v_max > v_min else 1e-6
            ax.set_xlim(v_min - padding, v_max + padding)
            
            # Remark the grid line at x=0 by making it thicker
            ax.axvline(0, color='gray', linestyle='-', linewidth=1.5, alpha=0.8)

        plt.tight_layout()

        # Save Plot
        date_prefix = get_file_date_prefix(start_times[0])
        out_file = Path(output_dir) / f"{date_prefix}_Aerosol_Backscatter_{wl_str}nm_synergy.png"
        plt.savefig(out_file, dpi=300, bbox_inches='tight')
        print(f"Saved synergy backscatter 2D profile plot: {out_file}")
        plt.close(fig)


def plot_aerosol_backscatter_l2_2d(dataset, output_dir):
    """Plot Aerosol Backscatter L2 2D profile when synergy group does not exist."""
    if not check_group_exists(dataset, 'L2_Data'):
        return

    l2_group = dataset.groups['L2_Data']
    if 'LIDAR_AERONET_synergy' in l2_group.groups:
        return

    required_vars = ['Start_Time_AVG_L2', 'Stop_Time_AVG_L2', 'range']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            return

    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    range_data = l2_group.variables['range'][:]

    # Find backscatter variables matching Aerosol_Backscatter_<XXX>nm_LR
    backscatter_vars = [v for v in l2_group.variables.keys() if v.startswith('Aerosol_Backscatter_') and v.endswith('_LR')]

    for var_name in backscatter_vars:
        # Extract XXX wavelength
        match = re.match(r'Aerosol_Backscatter_(\d+\.?\d*)nm_LR', var_name)
        if not match:
            continue
        wl_str = match.group(1)
        wl_val = float(wl_str)

        data = l2_group.variables[var_name][:]

        if data.ndim != 3:
            continue

        # Slices
        mid_time_idx = len(start_times) // 2
        mid_lrs_idx = data.shape[1] // 2
        profile_data = data[mid_time_idx, mid_lrs_idx, :]

        fig, ax = plt.subplots(figsize=(8, 10))

        # Wavelength color
        plot_color = get_wavelength_color(wl_val)

        # Plot profile vs range
        ax.plot(profile_data, range_data, color=plot_color, linewidth=1.5)

        ax.set_xlabel('Aerosol Backscatter profile [1/m/sr]', fontsize=11, fontweight='bold')
        ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
        ax.set_ylim(0, min(20000, np.max(range_data)))

        # Title
        t_start_str = format_utc_time(start_times[mid_time_idx])
        t_stop_str = format_utc_time(stop_times[mid_time_idx])
        title = f"Aerosol Backscatter @ {wl_str} nm\n{t_start_str} - {t_stop_str} UTC"
        ax.set_title(title, fontsize=12, fontweight='bold')

        ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)

        # Robust scaling for X axis (within 20000m range)
        mask = (range_data >= 0) & (range_data <= 20000)
        profile_subset = profile_data[mask]
        if profile_subset.size > 0:
            data_to_scale = np.asanyarray(profile_subset)
            if hasattr(data_to_scale, 'filled'):
                data_to_scale = data_to_scale.filled(np.nan)
                
            v_min = np.nanpercentile(data_to_scale, 1)
            v_max = np.nanpercentile(data_to_scale, 99)
            padding = (v_max - v_min) * 0.1 if v_max > v_min else 1e-6
            ax.set_xlim(v_min - padding, v_max + padding)
            
            # Remark the grid line at x=0 by making it thicker
            ax.axvline(0, color='gray', linestyle='-', linewidth=1.5, alpha=0.8)

        plt.tight_layout()

        # Save Plot as YYYYMMDD_Aerosol_Backscatter_<XXX>nm_synergy.png
        date_prefix = get_file_date_prefix(start_times[0])
        out_file = Path(output_dir) / f"{date_prefix}_Aerosol_Backscatter_{wl_str}nm_synergy.png"
        plt.savefig(out_file, dpi=300, bbox_inches='tight')
        print(f"Saved L2 backscatter 2D profile plot: {out_file}")
        plt.close(fig)


def plot_aerosol_backscatter_l2_non_lr_2d(dataset, output_dir):
    """Plot Aerosol Backscatter L2 2D profile when synergy group does not exist (non-LR version)."""
    if not check_group_exists(dataset, 'L2_Data'):
        return

    l2_group = dataset.groups['L2_Data']
    if 'LIDAR_AERONET_synergy' in l2_group.groups:
        return

    required_vars = ['Start_Time_AVG_L2', 'Stop_Time_AVG_L2', 'range']
    for v in required_vars:
        if not check_variable_exists(l2_group, v):
            return

    start_times = l2_group.variables['Start_Time_AVG_L2'][:]
    stop_times = l2_group.variables['Stop_Time_AVG_L2'][:]
    range_data = l2_group.variables['range'][:]

    # Find backscatter variables matching Aerosol_Backscatter_<XXX>nm
    backscatter_vars = [v for v in l2_group.variables.keys() if v.startswith('Aerosol_Backscatter_') and v.endswith('nm')]

    for var_name in backscatter_vars:
        # Extract XXX wavelength
        match = re.match(r'Aerosol_Backscatter_(\d+\.?\d*)nm$', var_name)
        if not match:
            continue
        wl_str = match.group(1)
        wl_val = float(wl_str)

        data = l2_group.variables[var_name][:]

        if data.ndim != 3:
            continue

        # Slices
        mid_time_idx = len(start_times) // 2
        mid_lrs_idx = data.shape[1] // 2
        profile_data = data[mid_time_idx, mid_lrs_idx, :]

        fig, ax = plt.subplots(figsize=(8, 10))

        # Wavelength color
        plot_color = get_wavelength_color(wl_val)

        # Plot profile vs range
        ax.plot(profile_data, range_data, color=plot_color, linewidth=1.5)

        ax.set_xlabel('Aerosol Backscatter profile [1/m/sr]', fontsize=11, fontweight='bold')
        ax.set_ylabel('Range [m]', fontsize=11, fontweight='bold')
        ax.set_ylim(0, min(20000, np.max(range_data)))

        # Title
        t_start_str = format_utc_time(start_times[mid_time_idx])
        t_stop_str = format_utc_time(stop_times[mid_time_idx])
        title = f"Aerosol Backscatter @ {wl_str} nm\n{t_start_str} - {t_stop_str} UTC"
        ax.set_title(title, fontsize=12, fontweight='bold')

        ax.grid(True, which='both', linestyle='--', linewidth=0.5, alpha=0.5)

        # Robust scaling for X axis (within 20000m range)
        mask = (range_data >= 0) & (range_data <= 20000)
        profile_subset = profile_data[mask]
        if profile_subset.size > 0:
            data_to_scale = np.asanyarray(profile_subset)
            if hasattr(data_to_scale, 'filled'):
                data_to_scale = data_to_scale.filled(np.nan)
                
            v_min = np.nanpercentile(data_to_scale, 1)
            v_max = np.nanpercentile(data_to_scale, 99)
            padding = (v_max - v_min) * 0.1 if v_max > v_min else 1e-6
            ax.set_xlim(v_min - padding, v_max + padding)
            
            # Remark the grid line at x=0 by making it thicker
            ax.axvline(0, color='gray', linestyle='-', linewidth=1.5, alpha=0.8)

        plt.tight_layout()

        # Save Plot as Aerosol_Backscatter_<XXX>nm.png
        out_file = Path(output_dir) / f"Aerosol_Backscatter_{wl_str}nm.png"
        plt.savefig(out_file, dpi=300, bbox_inches='tight')
        print(f"Saved L2 backscatter (non-LR) 2D profile plot: {out_file}")
        plt.close(fig)


def main():
    parser = argparse.ArgumentParser(description='Read and plot data from NetCDF files.')
    parser.add_argument('netcdf_file', type=str, help='Path to the NetCDF file to process')
    parser.add_argument('output_dir', type=str, help='Directory where the PNG files must be saved')
    args = parser.parse_args()

    netcdf_path = Path(args.netcdf_file)
    if not netcdf_path.exists():
        print(f"Error: File '{netcdf_path}' does not exist.")
        sys.exit(1)

    output_path = Path(args.output_dir)
    output_path.mkdir(parents=True, exist_ok=True)

    print(f"Opening NetCDF file: {netcdf_path.absolute()}")
    try:
        with nc.Dataset(netcdf_path, 'r') as dataset:
            # 1. Layer Mask
            plot_layer_mask(dataset, output_path)

            # 2. Raw Lidar Data L1
            plot_raw_lidar_data_l1(dataset, output_path)

            # 3. Range Corrected Lidar Signal L2
            plot_range_corrected_lidar_signal_l2(dataset, output_path)

            # Angstrom Exponent
            plot_angstrom_exponent(dataset, output_path)

            # Center of Mass
            plot_center_of_mass(dataset, output_path)

            # 4. AERONET vs Lidar synergy
            plot_aeronet_vs_lidar_and_angstrom(dataset, output_path)

            # 5. Aerosol Backscatter Synergy Colormap
            plot_aerosol_backscatter_synergy_colormap(dataset, output_path)

            # 6. Aerosol Backscatter Synergy 2D profile
            plot_aerosol_backscatter_synergy_2d(dataset, output_path)

            # 7. Aerosol Backscatter L2 2D profile (when synergy does not exist)
            plot_aerosol_backscatter_l2_2d(dataset, output_path)

            # 8. Aerosol Backscatter L2 2D profile (non-LR, when synergy does not exist)
            plot_aerosol_backscatter_l2_non_lr_2d(dataset, output_path)

    except Exception as e:
        print(f"Error processing NetCDF file: {e}")
        import traceback
        traceback.print_exc()
        sys.exit(1)

    print("Finished processing all plots successfully!")


if __name__ == '__main__':
    main()
