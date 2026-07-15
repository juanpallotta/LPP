#!/usr/bin/env python3
"""
LPP Statistical Analysis Script
================================
Refactored to follow high-quality Python standards.
Reads processed Lidar NetCDF results from daily subfolders formatted as YYYYMMDD_LPP_OUT,
performs statistical aggregation and slicing as configured, and saves NetCDF stats and plots.
"""

import os
import re
import sys
import glob
import argparse
import warnings
from datetime import datetime, timezone
from typing import Dict, List, Tuple, Any, Optional
from dataclasses import dataclass, field
import numpy as np
import netCDF4 as nc
import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
import matplotlib.dates as mdates

# Suppress warnings
warnings.filterwarnings("ignore", category=DeprecationWarning)
warnings.filterwarnings("ignore", category=RuntimeWarning)

# Color constants
COLOR_RED = "\033[91m"
COLOR_VIOLET = "\033[95m"
COLOR_RESET = "\033[0m"


# Custom warnings formatter to print python warnings in violet
def custom_showwarning(
    message: Any,
    category: Any,
    filename: str,
    lineno: int,
    file: Optional[Any] = None,
    line: Optional[str] = None
) -> None:
    sys.stderr.write(f"{COLOR_VIOLET}Warning: {message}{COLOR_RESET}\n")


warnings.showwarning = custom_showwarning


# ---------------------------------------------------------------------------
# Core Dataclasses
# ---------------------------------------------------------------------------
@dataclass
class VariableConfig:
    """Configuration definition for a single NetCDF variable."""
    variable: str
    dimensions: Optional[List[str]] = None
    dim_stat: Optional[str] = None
    plot_dim: Optional[str] = None
    plot_max_dim: Optional[Any] = None
    slice_3d_dim: Optional[str] = None
    slice_3d_value: float = 50.0
    stats: List[str] = field(default_factory=lambda: ["mean"])
    plot_type: List[str] = field(default_factory=lambda: ["line"])


@dataclass
class StatsConfig:
    """Global configuration settings for the stats run."""
    input_path: str
    output_path: str
    timeframe_stats: List[str]
    variables: List[VariableConfig] = field(default_factory=list)


# ---------------------------------------------------------------------------
# Configuration Parsing
# ---------------------------------------------------------------------------
class ConfigParser:
    """Parses LPP Stats configuration file."""

    @staticmethod
    def parse(path: str) -> StatsConfig:
        """Parse configuration file and return a StatsConfig object."""
        if not os.path.exists(path):
            raise FileNotFoundError(f"Configuration file not found: {path}")

        with open(path, "r") as f:
            lines = f.readlines()

        input_path: Optional[str] = None
        output_path: Optional[str] = None
        timeframe_stats: List[str] = []
        variables: List[VariableConfig] = []
        current_var: Optional[Dict[str, Any]] = None

        for line in lines:
            line_strip = line.strip()

            # Check for variable block start
            if line_strip.lower().startswith("# variable") or line_strip.lower().startswith("#variable"):
                if current_var and "Variable" in current_var:
                    variables.append(ConfigParser._build_var_config(current_var))
                current_var = {}
                continue

            # Ignore comments/empty lines unless it's a variable block start
            if not line_strip or (line_strip.startswith("#") and not (
                line_strip.lower().startswith("# variable") or line_strip.lower().startswith("#variable")
            )):
                continue

            # Remove inline comments
            if "#" in line_strip:
                line_strip = line_strip.split("#")[0].strip()

            if "=" not in line_strip:
                continue

            key, val = line_strip.split("=", 1)
            key = key.strip()
            val = val.strip().strip('"').strip("'")

            if current_var is not None:
                if key == "Variable":
                    current_var["Variable"] = val
                elif key == "Dimensions":
                    current_var["Dimensions"] = [
                        d.strip().strip('"').strip("'")
                        for d in val.split(",") if d.strip()
                    ]
                elif key == "DimStat":
                    current_var["DimStat"] = val
                elif key == "PlotDim":
                    current_var["PlotDim"] = val
                elif key == "PlotMaxDim":
                    try:
                        current_var["PlotMaxDim"] = float(val)
                    except ValueError:
                        current_var["PlotMaxDim"] = val
                elif key == "Slice3Dim":
                    current_var["Slice3Dim"] = val
                elif key == "Slice3Value":
                    try:
                        current_var["Slice3Value"] = float(val)
                    except ValueError:
                        current_var["Slice3Value"] = val
                elif key == "Stats":
                    current_var["Stats"] = [
                        s.strip().strip('"').strip("'").lower()
                        for s in val.split(",") if s.strip()
                    ]
                elif key == "PlotType":
                    current_var["PlotType"] = [
                        p.strip().strip('"').strip("'").lower()
                        for p in val.split(",") if p.strip()
                    ]
            else:
                if key == "Input_Path":
                    input_path = os.path.abspath(val)
                elif key == "Output_Path":
                    output_path = os.path.abspath(val)
                elif key == "timeframe_stats":
                    timeframe_stats = [
                        t.strip().strip('"').strip("'").lower()
                        for t in val.split(",") if t.strip()
                    ]

        # Append final variable block
        if current_var and "Variable" in current_var:
            variables.append(ConfigParser._build_var_config(current_var))

        # Validations
        if not input_path:
            raise ValueError("Configuration missing Input_Path.")
        if not output_path:
            raise ValueError("Configuration missing Output_Path.")
        if not variables:
            raise ValueError("Configuration has no Variable definitions.")
        if not timeframe_stats:
            timeframe_stats = ["monthly"]

        return StatsConfig(
            input_path=input_path,
            output_path=output_path,
            timeframe_stats=timeframe_stats,
            variables=variables
        )

    @staticmethod
    def _build_var_config(raw_var: Dict[str, Any]) -> VariableConfig:
        """Helper to instantiate VariableConfig dataclass with defaults."""
        return VariableConfig(
            variable=raw_var["Variable"],
            dimensions=raw_var.get("Dimensions"),
            dim_stat=raw_var.get("DimStat"),
            plot_dim=raw_var.get("PlotDim"),
            plot_max_dim=raw_var.get("PlotMaxDim"),
            slice_3d_dim=raw_var.get("Slice3Dim"),
            slice_3d_value=raw_var.get("Slice3Value", 50.0),
            stats=raw_var.get("Stats", ["mean"]),
            plot_type=raw_var.get("PlotType", ["line"])
        )


# ---------------------------------------------------------------------------
# File Discovery & Timeframe Grouping
# ---------------------------------------------------------------------------
class LppDataFinder:
    """Finds daily LPP datasets and handles groupings."""

    @staticmethod
    def discover_daily_data(input_path: str) -> List[Tuple[str, str]]:
        """Find all daily folders YYYYMMDD_LPP_OUT and locate their NetCDF file."""
        days = []
        if not os.path.isdir(input_path):
            print(f"{COLOR_VIOLET}[warning] Input directory does not exist: {input_path}{COLOR_RESET}")
            return sorted(days)

        pattern = re.compile(r"^(\d{8})_LPP_OUT$")
        for name in os.listdir(input_path):
            full_path = os.path.join(input_path, name)
            if not os.path.isdir(full_path):
                continue
            match = pattern.match(name)
            if match:
                date_str = match.group(1)
                nc_files = glob.glob(os.path.join(full_path, "*.nc"))
                if nc_files:
                    days.append((date_str, os.path.abspath(nc_files[0])))
        return sorted(days)

    @staticmethod
    def get_iso_week(date_str: str) -> str:
        """Convert YYYYMMDD to ISO week string YYYY_Www."""
        dt = datetime.strptime(date_str, "%Y%m%d")
        year, week, _ = dt.isocalendar()
        return f"{year}_W{week:02d}"

    @staticmethod
    def get_season(date_str: str) -> str:
        """Convert YYYYMMDD to season string YYYY_DJF, YYYY_MAM, etc."""
        mo = int(date_str[4:6])
        y = int(date_str[:4])
        if mo in (12, 1, 2):
            if mo == 12:
                y += 1
            return f"{y}_DJF"
        elif mo in (3, 4, 5):
            return f"{y}_MAM"
        elif mo in (6, 7, 8):
            return f"{y}_JJA"
        elif mo in (9, 10, 11):
            return f"{y}_SON"
        return f"{y}_unknown"

    @classmethod
    def group_days_by_timeframe(
        cls,
        days: List[Tuple[str, str]],
        timeframe: str
    ) -> Dict[str, List[Tuple[str, str]]]:
        """Group day list by a specific timeframe cluster."""
        groups: Dict[str, List[Tuple[str, str]]] = {}
        for date_str, nc_path in days:
            if timeframe == "daily":
                key = date_str
            elif timeframe == "weekly":
                key = cls.get_iso_week(date_str)
            elif timeframe == "monthly":
                key = date_str[:6]
            elif timeframe == "seasonal":
                key = cls.get_season(date_str)
            elif timeframe == "yearly":
                key = date_str[:4]
            else:
                key = "all"
            groups.setdefault(key, []).append((date_str, nc_path))
        return groups


# ---------------------------------------------------------------------------
# Dataset Cache for Performance
# ---------------------------------------------------------------------------
class DatasetCache:
    """Caches open NetCDF Dataset objects to avoid repeatedly opening/closing files."""

    def __init__(self) -> None:
        self._cache: Dict[str, nc.Dataset] = {}

    def get(self, path: str) -> nc.Dataset:
        if path not in self._cache:
            self._cache[path] = nc.Dataset(path, "r")
        return self._cache[path]

    def close_all(self) -> None:
        for ds in self._cache.values():
            try:
                ds.close()
            except Exception:
                pass
        self._cache.clear()


# ---------------------------------------------------------------------------
# Variable Processor & Filters
# ---------------------------------------------------------------------------
class LppVariableProcessor:
    """Resolves, filters, slices, and aggregates variable data from NetCDF."""

    @staticmethod
    def check_synergy_group_exists(nc_paths: List[Tuple[str, str]], cache: DatasetCache) -> bool:
        """Checks if the group '/L2_Data/LIDAR_AERONET_synergy/' exists in any NetCDF file."""
        for _, nc_path in nc_paths:
            try:
                ds = cache.get(nc_path)
                if "L2_Data" in ds.groups:
                    g = ds.groups["L2_Data"]
                    if "LIDAR_AERONET_synergy" in g.groups:
                        return True
            except Exception:
                pass
        return False

    @staticmethod
    def filter_variables_for_group(
        variables: List[VariableConfig],
        has_synergy: bool
    ) -> List[VariableConfig]:
        """Filters variables based on backscatter special rules."""
        filtered_vars = []
        processed_wavelengths = set()
        backscatter_processed_no_wavelength = False

        for var_cfg in variables:
            var_path = var_cfg.variable
            var_name = os.path.basename(var_path)

            if var_name.startswith("Aerosol_Backscatter_"):
                # Extract wavelength (e.g. 532nm, 355nm)
                wave_match = re.search(r"(\d{3}nm)", var_name)
                wavelength = wave_match.group(1) if wave_match else None

                is_lr = var_name.endswith("_LR") or "_LR_" in var_name or (
                    var_name.startswith("Aerosol_Backscatter_") and var_name.endswith("_LR")
                )

                # Rule 1: only plot "/L2_Data/Aerosol_Backscatter_<XXX>nm_LR" if synergy group does not exist
                if is_lr and has_synergy:
                    print(f"   [special-case] Skipping variable '{var_path}' because synergy group exists.")
                    continue

                # Rule 2: only plot one Aerosol_Backscatter_ variable per wavelength
                if wavelength:
                    if wavelength in processed_wavelengths:
                        print(f"   [special-case] Skipping variable '{var_path}' because another "
                              f"'Aerosol_Backscatter_' variable for {wavelength} is already processed.")
                        continue
                    processed_wavelengths.add(wavelength)
                else:
                    if backscatter_processed_no_wavelength:
                        print(f"   [special-case] Skipping variable '{var_path}' because another "
                              f"'Aerosol_Backscatter_' variable is already processed.")
                        continue
                    backscatter_processed_no_wavelength = True

            filtered_vars.append(var_cfg)

        return filtered_vars

    @staticmethod
    def resolve_variable(dataset: nc.Dataset, path: str) -> Optional[nc.Variable]:
        """Walk through groups to find variable."""
        parts = [p for p in path.strip("/").split("/") if p]
        node = dataset
        for part in parts[:-1]:
            if part in node.groups:
                node = node.groups[part]
            else:
                return None
        if parts[-1] in node.variables:
            return node.variables[parts[-1]]
        return None

    @classmethod
    def resolve_coordinate_variable(
        cls,
        dataset: nc.Dataset,
        dim_name: str,
        var_path: Optional[str] = None
    ) -> Optional[nc.Variable]:
        """Find the NetCDF variable representing a dimension's coordinates."""
        if var_path:
            parts = [p for p in var_path.strip("/").split("/") if p]
            if len(parts) > 1:
                parent_group_path = "/".join(parts[:-1])
                c_var = cls.resolve_variable(dataset, f"{parent_group_path}/{dim_name}")
                if c_var is not None:
                    return c_var

                if "time" in dim_name.lower():
                    candidates = [
                        f"{parent_group_path}/Start_Time_AVG_L2",
                        f"{parent_group_path}/Start_Time_LIDAR",
                        f"{parent_group_path}/Start_Time",
                        f"{parent_group_path}/Start_Time_AVG_L1",
                        f"{parent_group_path}/Raw_Data_Start_Time",
                        f"{parent_group_path}/time",
                        f"{parent_group_path}/time_LIDAR",
                        f"{parent_group_path}/time_avg_L2"
                    ]
                    for cand in candidates:
                        c_var = cls.resolve_variable(dataset, cand)
                        if c_var is not None:
                            return c_var

        # Global fallbacks
        for path in (dim_name, f"L2_Data/{dim_name}", f"L1_Data/{dim_name}"):
            c_var = cls.resolve_variable(dataset, path)
            if c_var is not None:
                return c_var

        if "time" in dim_name.lower():
            candidates = [
                "L2_Data/Start_Time_AVG_L2",
                "L2_Data/Start_Time_LIDAR",
                "L2_Data/Start_Time",
                "L1_Data/Start_Time_AVG_L1",
                "L1_Data/Start_Time_LIDAR",
                "L1_Data/Start_Time",
                "Start_Time_AVG_L2",
                "Start_Time_LIDAR",
                "Start_Time",
                "Raw_Data_Start_Time"
            ]
            for cand in candidates:
                c_var = cls.resolve_variable(dataset, cand)
                if c_var is not None:
                    return c_var

            # Recursive group search fallback
            def search_time_var(group):
                for v_name, v_obj in group.variables.items():
                    if "time" in v_name.lower() and dim_name in v_obj.dimensions:
                        return v_obj
                for g_name, g_obj in group.groups.items():
                    res = search_time_var(g_obj)
                    if res is not None:
                        return res
                return None

            c_var = search_time_var(dataset)
            if c_var is not None:
                return c_var

        return None

    @classmethod
    def slice_and_aggregate_variable(
        cls,
        nc_paths: List[Tuple[str, str]],
        var_cfg: VariableConfig,
        cache: DatasetCache
    ) -> Tuple[
        Optional[np.ma.MaskedArray],
        Optional[int],
        Optional[List[str]],
        Optional[Dict[str, np.ndarray]]
    ]:
        """Read a variable, slice if 3D, and align data into a single array."""
        var_path = var_cfg.variable
        dim_stat = var_cfg.dim_stat
        expected_dims = var_cfg.dimensions
        slice_dim = var_cfg.slice_3d_dim
        slice_val = var_cfg.slice_3d_value

        all_data_list = []
        all_coords_list = []
        coord_values = {}
        actual_dims = None

        for _, nc_path in nc_paths:
            try:
                ds = cache.get(nc_path)
                nc_var = cls.resolve_variable(ds, var_path)
                if nc_var is None:
                    print(f"  {COLOR_VIOLET}[warning] Variable '{var_path}' not found "
                          f"in {nc_path}. Skipping this day.{COLOR_RESET}")
                    continue

                if expected_dims and list(nc_var.dimensions) != expected_dims:
                    print(f"  {COLOR_VIOLET}[warning] Dimensions mismatch for '{var_path}' "
                          f"in {nc_path}: Config: {expected_dims}, "
                          f"File: {list(nc_var.dimensions)}. Skipping this day.{COLOR_RESET}")
                    continue

                if actual_dims is None:
                    actual_dims = list(nc_var.dimensions)

                data = np.ma.masked_invalid(nc_var[:])
                if "LR" in var_path:
                    data = np.ma.masked_where((data > 100) | (data < 25), data)
                if "Center_of_Mass" in var_path:
                    data = np.ma.masked_where(data < 0, data)
                dims = list(nc_var.dimensions)

                # Slice 3D variable
                if len(dims) == 3:
                    s_dim = slice_dim if slice_dim else (dims[1] if dims[1] != dim_stat else dims[0])
                    if s_dim in dims:
                        s_idx = dims.index(s_dim)
                        coord_var = cls.resolve_variable(ds, s_dim) or cls.resolve_variable(ds, f"L2_Data/{s_dim}")
                        if coord_var is not None:
                            coords = np.asarray(coord_var[:])
                            idx = np.argmin(np.abs(coords - slice_val))
                        else:
                            idx = 0

                        if s_idx == 0:
                            data = data[idx, :, :]
                        elif s_idx == 1:
                            data = data[:, idx, :]
                        else:
                            data = data[:, :, idx]
                        dims.pop(s_idx)

                # Coordinate handling
                day_coords = None
                c_var = cls.resolve_coordinate_variable(ds, dim_stat, var_path)
                if c_var is not None:
                    day_coords = np.asarray(c_var[:])
                else:
                    day_coords = np.arange(len(data))

                for d in dims:
                    if d not in coord_values:
                        c_var_d = cls.resolve_coordinate_variable(ds, d, var_path)
                        if c_var_d is not None:
                            coord_values[d] = np.asarray(c_var_d[:])

                all_data_list.append((dims, data))
                all_coords_list.append(day_coords)
            except Exception as e:
                print(f"  {COLOR_RED}[error] Error reading {nc_path}: {e}{COLOR_RESET}")

        if not all_data_list:
            return None, None, None, None

        final_dims = all_data_list[0][0]
        is_1d_dim_plot_equal = (len(final_dims) == 1 and dim_stat == var_cfg.plot_dim)

        if is_1d_dim_plot_equal:
            concatenated_data = np.ma.concatenate([item[1] for item in all_data_list], axis=0)
            stat_axis = 0
            concat_coords = np.concatenate(all_coords_list)
            sort_idx = np.argsort(concat_coords)
            coord_values[dim_stat] = concat_coords[sort_idx]
            concatenated_data = concatenated_data[sort_idx]
            return concatenated_data, stat_axis, final_dims, coord_values

        # Standard multi-dimensional alignment
        num_dims = len(all_data_list[0][1].shape)
        min_shape = list(all_data_list[0][1].shape)

        concat_axis = None
        if dim_stat in final_dims and dim_stat != var_cfg.plot_dim:
            concat_axis = final_dims.index(dim_stat)

        for item in all_data_list[1:]:
            for idx in range(num_dims):
                if idx == concat_axis:
                    continue
                min_shape[idx] = min(min_shape[idx], item[1].shape[idx])

        for idx, d in enumerate(final_dims):
            if idx == concat_axis:
                continue
            if d in coord_values:
                coord_values[d] = coord_values[d][:min_shape[idx]]

        aligned_items = []
        for item in all_data_list:
            slices = tuple(slice(0, min_shape[idx]) if idx != concat_axis else slice(None) for idx in range(num_dims))
            aligned_items.append(item[1][slices])

        if dim_stat in final_dims:
            if dim_stat == var_cfg.plot_dim:
                concatenated_data = np.ma.stack(aligned_items, axis=0)
                stat_axis = 0
                final_dims = ["ensemble_days"] + final_dims
            else:
                stat_axis = final_dims.index(dim_stat)
                concatenated_data = np.ma.concatenate(aligned_items, axis=stat_axis)
        else:
            concatenated_data = np.ma.stack(aligned_items, axis=0)
            stat_axis = 0
            final_dims = ["ensemble_days"] + final_dims

        return concatenated_data, stat_axis, final_dims, coord_values


# ---------------------------------------------------------------------------
# Plotting Engine
# ---------------------------------------------------------------------------
class LppPlotter:
    """Generates figures and statistical distribution plots."""

    @staticmethod
    def get_robust_limits(
        data: np.ndarray,
        percentile_low: float = 1,
        percentile_high: float = 99,
        padding: float = 0.05
    ) -> Tuple[Optional[float], Optional[float]]:
        """Calculate robust min/max limits ignoring outliers using percentiles."""
        clean = data.compressed() if isinstance(data, np.ma.MaskedArray) else data.ravel()
        clean = clean[np.isfinite(clean)]
        if len(clean) == 0:
            return None, None
        low = np.percentile(clean, percentile_low)
        high = np.percentile(clean, percentile_high)
        span = high - low
        if span == 0:
            span = abs(low) if low != 0 else 1.0
        return float(low - padding * span), float(high + padding * span)

    @classmethod
    def generate_plots(
        cls,
        output_dir: str,
        timeframe_key: str,
        var_cfg: VariableConfig,
        stats_results: Dict[str, np.ndarray],
        coord_values: Dict[str, np.ndarray],
        raw_data: np.ndarray,
        final_dims: List[str],
        stat_axis: int
    ) -> None:
        """Generate and save beautiful plots according to the configuration."""
        var_name = os.path.basename(var_cfg.variable)
        plot_types = var_cfg.plot_type
        plot_dim = var_cfg.plot_dim
        stats_to_plot = var_cfg.stats

        # Determine coordinates
        plot_coord = None
        if plot_dim and plot_dim in coord_values:
            plot_coord = coord_values[plot_dim]

        if plot_coord is None:
            for _, stat_arr in stats_results.items():
                if stat_arr.ndim > 0:
                    plot_coord = np.arange(stat_arr.shape[0])
                    break
            if plot_coord is None:
                plot_coord = np.array([0])

        # Filter coordinates and data using PlotMaxDim
        plot_max_dim = var_cfg.plot_max_dim
        if plot_max_dim is None:
            if plot_dim in ("range", "height"):
                plot_max_dim = 20000.0
            elif plot_coord is not None and len(plot_coord) > 0:
                plot_max_dim = float(np.max(plot_coord))

        if plot_coord is not None and plot_max_dim is not None and len(plot_coord) > 0:
            valid_indices = np.where(plot_coord <= plot_max_dim)[0]
            if len(valid_indices) > 0:
                plot_coord = plot_coord[valid_indices]

                # Filter stats
                filtered_stats = {}
                for stat_name, stat_arr in stats_results.items():
                    if stat_arr.ndim > 0:
                        reduced_dims = [d for d in final_dims if d != final_dims[stat_axis]]
                        if plot_dim in reduced_dims:
                            p_axis = reduced_dims.index(plot_dim)
                            sl = [slice(None)] * stat_arr.ndim
                            sl[p_axis] = valid_indices
                            filtered_stats[stat_name] = stat_arr[tuple(sl)]
                        else:
                            filtered_stats[stat_name] = stat_arr
                    else:
                        filtered_stats[stat_name] = stat_arr
                stats_results = filtered_stats

                # Filter raw_data
                if plot_dim in final_dims:
                    r_axis = final_dims.index(plot_dim)
                    sl = [slice(None)] * raw_data.ndim
                    sl[r_axis] = valid_indices
                    raw_data = raw_data[tuple(sl)]

        is_time_plot = False
        x_plot_values = plot_coord
        if plot_dim and ("time" in plot_dim.lower() or "date" in plot_dim.lower()):
            if plot_coord is not None and len(plot_coord) > 0 and np.all(plot_coord > 1e8):
                is_time_plot = True
                x_plot_values = [datetime.fromtimestamp(ts, timezone.utc) for ts in plot_coord]

        if "355nm" in var_cfg.variable and "532nm" in var_cfg.variable:
            colors = {"mean": "violet", "median": "#ef6c00", "std": "#e1bee7"}
        elif "355nm" in var_cfg.variable:
            colors = {"mean": "blue", "median": "#ef6c00", "std": "#90caf9"}
        elif "532nm" in var_cfg.variable:
            colors = {"mean": "green", "median": "#ef6c00", "std": "#a5d6a7"}
        else:
            colors = {"mean": "#1a3a6b", "median": "#ef6c00", "std": "#7ec8e3"}
        line_styles = {"mean": "-", "median": "--", "std": ":"}

        for ptype in plot_types:
            fig_name = f"{timeframe_key}_{var_name}_{ptype}.png"
            fig_path = os.path.join(output_dir, fig_name)

            if ptype == "line":
                fig, ax = plt.subplots(figsize=(8, 5.5))
                is_1d_dim_plot_equal = (len(final_dims) == 1 and plot_dim == var_cfg.dim_stat)

                if is_1d_dim_plot_equal:
                    if plot_dim == "range":
                        ax.plot(raw_data, x_plot_values, color=colors["mean"], label=var_name, linewidth=1.5)
                        if "mean" in stats_results:
                            mean_val = float(stats_results["mean"])
                            ax.axvline(mean_val, color=colors["mean"], linestyle="--", label=f"Mean: {mean_val:.2f}")
                            if "std" in stats_results:
                                std_val = float(stats_results["std"])
                                ax.fill_betweenx(x_plot_values, mean_val - std_val, mean_val + std_val,
                                                 color=colors["std"], alpha=0.2, label="±1 Std Dev")
                        elif "median" in stats_results:
                            median_val = float(stats_results["median"])
                            ax.axvline(median_val, color=colors["median"], linestyle="-.",
                                       label=f"Median: {median_val:.2f}")

                        ax.set_ylabel("Altitude (m)")
                        ax.set_xlabel(var_name)
                        if len(x_plot_values) > 1:
                            ax.set_ylim(x_plot_values[0], x_plot_values[-1])
                        xmin, xmax = cls.get_robust_limits(raw_data)
                        if xmin is not None and xmax is not None:
                            ax.set_xlim(xmin, xmax)
                    else:
                        ax.plot(x_plot_values, raw_data, color=colors["mean"], label=var_name, linewidth=1.5)
                        if "mean" in stats_results:
                            mean_val = float(stats_results["mean"])
                            ax.axhline(mean_val, color=colors["mean"], linestyle="--", label=f"Mean: {mean_val:.2f}")
                            if "std" in stats_results:
                                std_val = float(stats_results["std"])
                                ax.fill_between(x_plot_values, mean_val - std_val, mean_val + std_val,
                                                color=colors["std"], alpha=0.2, label="±1 Std Dev")
                        elif "median" in stats_results:
                            median_val = float(stats_results["median"])
                            ax.axhline(median_val, color=colors["median"], linestyle="-.",
                                       label=f"Median: {median_val:.2f}")

                        ax.set_xlabel(plot_dim if plot_dim else "Index")
                        ax.set_ylabel(var_name)
                        if len(x_plot_values) > 1:
                            ax.set_xlim(x_plot_values[0], x_plot_values[-1])
                        ymin, ymax = cls.get_robust_limits(raw_data)
                        if ymin is not None and ymax is not None:
                            ax.set_ylim(ymin, ymax)

                elif "mean" in stats_results and "std" in stats_results and len(plot_coord) > 1:
                    mean_val = stats_results["mean"]
                    std_val = stats_results["std"]
                    if plot_dim == "range":
                        ax.plot(mean_val, x_plot_values, color=colors["mean"], label="Mean", linewidth=2)
                        ax.fill_betweenx(x_plot_values, mean_val - std_val, mean_val + std_val,
                                         color=colors["std"], alpha=0.3, label="±1 Std Dev")
                        ax.set_ylabel("Altitude (m)")
                        ax.set_xlabel(var_name)
                        ax.set_ylim(x_plot_values[0], x_plot_values[-1])
                        xmin, xmax = cls.get_robust_limits(np.ma.concatenate([mean_val - std_val, mean_val + std_val]))
                        if xmin is not None and xmax is not None:
                            ax.set_xlim(xmin, xmax)
                    elif plot_dim == "height":
                        ax.plot(x_plot_values, mean_val, color=colors["mean"], label="Mean", linewidth=2)
                        ax.fill_between(x_plot_values, mean_val - std_val, mean_val + std_val,
                                         color=colors["std"], alpha=0.3, label="±1 Std Dev")
                        ax.set_xlabel(plot_dim)
                        ax.set_ylabel(var_name)
                        ax.set_xlim(x_plot_values[0], x_plot_values[-1])
                        ymin, ymax = cls.get_robust_limits(np.ma.concatenate([mean_val - std_val, mean_val + std_val]))
                        if ymin is not None and ymax is not None:
                            ax.set_ylim(ymin, ymax)
                    else:
                        ax.plot(x_plot_values, mean_val, color=colors["mean"], label="Mean", linewidth=2)
                        ax.fill_between(x_plot_values, mean_val - std_val, mean_val + std_val,
                                         color=colors["std"], alpha=0.3, label="±1 Std Dev")
                        ax.set_xlabel(plot_dim if plot_dim else "Index")
                        ax.set_ylabel(var_name)
                        ax.set_xlim(x_plot_values[0], x_plot_values[-1])
                        ymin, ymax = cls.get_robust_limits(np.ma.concatenate([mean_val - std_val, mean_val + std_val]))
                        if ymin is not None and ymax is not None:
                            ax.set_ylim(ymin, ymax)
                else:
                    plotted_vals = []
                    for stat_name in stats_to_plot:
                        if stat_name in stats_results:
                            stat_val = stats_results[stat_name]
                            if stat_val.ndim == 0:
                                continue
                            if plot_dim == "range":
                                ax.plot(stat_val, x_plot_values, color=colors.get(stat_name, "#424242"),
                                        linestyle=line_styles.get(stat_name, "-"),
                                        label=stat_name.capitalize(), linewidth=2)
                            else:
                                ax.plot(x_plot_values, stat_val, color=colors.get(stat_name, "#424242"),
                                        linestyle=line_styles.get(stat_name, "-"),
                                        label=stat_name.capitalize(), linewidth=2)
                            plotted_vals.append(stat_val)

                    if plot_dim == "range":
                        ax.set_ylabel("Altitude (m)")
                        ax.set_xlabel(var_name)
                        if len(x_plot_values) > 1:
                            ax.set_ylim(x_plot_values[0], x_plot_values[-1])
                        if plotted_vals:
                            xmin, xmax = cls.get_robust_limits(
                                np.ma.concatenate([np.ma.asarray(v).ravel() for v in plotted_vals])
                            )
                            if xmin is not None and xmax is not None:
                                ax.set_xlim(xmin, xmax)
                    else:
                        ax.set_xlabel(plot_dim if plot_dim else "Index")
                        ax.set_ylabel(var_name)
                        if len(x_plot_values) > 1:
                            ax.set_xlim(x_plot_values[0], x_plot_values[-1])
                        if plotted_vals:
                            ymin, ymax = cls.get_robust_limits(
                                np.ma.concatenate([np.ma.asarray(v).ravel() for v in plotted_vals])
                            )
                            if ymin is not None and ymax is not None:
                                ax.set_ylim(ymin, ymax)

                if is_time_plot:
                    ax.xaxis.set_major_formatter(mdates.DateFormatter('%H:%M'))
                    fig.autofmt_xdate()

                ax.grid(True, linestyle="--", alpha=0.6)
                ax.legend(loc="best")
                ax.set_title(f"{var_name} - {timeframe_key}")
                if "Angstrom" in var_cfg.variable:
                    if plot_dim == "range":
                        ax.set_xlim(-5, 5)
                    else:
                        ax.set_ylim(-5, 5)
                plt.tight_layout()
                plt.savefig(fig_path, dpi=150)
                plt.close(fig)
                print(f"    Saved plot: {fig_path}")

            elif ptype in ("box", "violin"):
                fig, ax = plt.subplots(figsize=(6, 5))
                clean_data = raw_data.compressed() if isinstance(raw_data, np.ma.MaskedArray) else raw_data.ravel()
                clean_data = clean_data[np.isfinite(clean_data)]

                if len(clean_data) > 0:
                    if ptype == "box":
                        ax.boxplot(clean_data, patch_artist=True,
                                   boxprops=dict(facecolor="#90caf9", color="#1565c0"),
                                   medianprops=dict(color="#d32f2f", linewidth=2),
                                   showmeans=True, meanline=True,
                                   meanprops=dict(color='#1a3a6b', linestyle='--', linewidth=1.5),
                                   flierprops=dict(marker='o', markerfacecolor='#757575',
                                                   markeredgecolor='#757575', markersize=4))

                        import matplotlib.lines as mlines
                        mean_handle = mlines.Line2D([], [], color='#1a3a6b', linestyle='--',
                                                    linewidth=1.5, label='Mean')
                        median_handle = mlines.Line2D([], [], color='#d32f2f', linewidth=2, label='Median')
                        outlier_handle = mlines.Line2D([], [], marker='o', color='none',
                                                       markerfacecolor='#757575', markeredgecolor='#757575',
                                                       markersize=5, label='Outliers')
                        ax.legend(handles=[mean_handle, median_handle, outlier_handle], loc="upper right")
                    else:
                        ax.violinplot(clean_data, showmeans=True, showmedians=True)

                    if ptype != "box":
                        if "mean" in stats_results:
                            mean_val = stats_results["mean"]
                            if hasattr(mean_val, "ndim") and mean_val.ndim > 0:
                                mean_val = np.ma.mean(mean_val)
                            ax.axhline(mean_val, color=colors["mean"], linestyle="--",
                                       label=f"Mean: {float(mean_val):.2f}")
                        if "median" in stats_results:
                            median_val = stats_results["median"]
                            if hasattr(median_val, "ndim") and median_val.ndim > 0:
                                median_val = np.ma.median(median_val)
                            ax.axhline(median_val, color=colors["median"], linestyle="-.",
                                       label=f"Median: {float(median_val):.2f}")
                        ax.legend(loc="best")

                    ax.set_title(f"{var_name} Distribution - {timeframe_key}")
                    ax.set_ylabel(var_name)
                    ymin, ymax = cls.get_robust_limits(clean_data)
                    if ymin is not None and ymax is not None:
                        ax.set_ylim(ymin, ymax)
                else:
                    ax.text(0.5, 0.5, "No finite data to plot", ha="center", va="center")

                if "Angstrom" in var_cfg.variable:
                    ax.set_ylim(-5, 5)
                plt.tight_layout()
                plt.savefig(fig_path, dpi=150)
                plt.close(fig)
                print(f"    Saved plot: {fig_path}")

            elif ptype == "histogram":
                fig, ax = plt.subplots(figsize=(7, 5))
                clean_data = raw_data.compressed() if isinstance(raw_data, np.ma.MaskedArray) else raw_data.ravel()
                clean_data = clean_data[np.isfinite(clean_data)]
                if len(clean_data) > 0:
                    bins = min(20, max(5, int(np.sqrt(len(clean_data)))))
                    ax.hist(clean_data, bins=bins, color="#4caf50", alpha=0.7, edgecolor="black",
                            label=f"N = {len(clean_data)}")
                    ax.set_title(f"{var_name} Histogram - {timeframe_key}")
                    ax.set_xlabel(var_name)
                    ax.set_ylabel("Frequency")
                    ax.grid(True, linestyle="--", alpha=0.6)
                    ax.legend(loc="upper right")
                    xmin, xmax = cls.get_robust_limits(clean_data)
                    if xmin is not None and xmax is not None:
                        ax.set_xlim(xmin, xmax)
                else:
                    ax.text(0.5, 0.5, "No finite data to plot", ha="center", va="center")

                plt.tight_layout()
                plt.savefig(fig_path, dpi=150)
                plt.close(fig)
                print(f"    Saved plot: {fig_path}")

            elif ptype == "scatter":
                fig, ax = plt.subplots(figsize=(8, 5.5))
                is_1d_dim_plot_equal = (len(final_dims) == 1 and plot_dim == var_cfg.dim_stat)

                if is_1d_dim_plot_equal:
                    if plot_dim == "range":
                        ax.scatter(raw_data, x_plot_values, color="#1565c0", alpha=0.8, edgecolors="none")
                        if "mean" in stats_results:
                            mean_val = float(stats_results["mean"])
                            ax.axvline(mean_val, color=colors["mean"], linestyle="--", label=f"Mean: {mean_val:.2f}")
                        elif "median" in stats_results:
                            median_val = float(stats_results["median"])
                            ax.axvline(median_val, color=colors["median"], linestyle="-.",
                                       label=f"Median: {median_val:.2f}")
                        ax.set_ylabel("Altitude (m)")
                        ax.set_xlabel(var_name)
                        ax.set_ylim(x_plot_values[0], x_plot_values[-1])
                        xmin, xmax = cls.get_robust_limits(raw_data)
                        if xmin is not None and xmax is not None:
                            ax.set_xlim(xmin, xmax)
                    else:
                        ax.scatter(x_plot_values, raw_data, color="#1565c0", alpha=0.8, edgecolors="none")
                        if "mean" in stats_results:
                            mean_val = float(stats_results["mean"])
                            ax.axhline(mean_val, color=colors["mean"], linestyle="--", label=f"Mean: {mean_val:.2f}")
                        elif "median" in stats_results:
                            median_val = float(stats_results["median"])
                            ax.axhline(median_val, color=colors["median"], linestyle="-.",
                                       label=f"Median: {median_val:.2f}")
                        ax.set_xlabel(plot_dim if plot_dim else "Index")
                        ax.set_ylabel(var_name)
                        ax.set_xlim(x_plot_values[0], x_plot_values[-1])
                        ymin, ymax = cls.get_robust_limits(raw_data)
                        if ymin is not None and ymax is not None:
                            ax.set_ylim(ymin, ymax)

                elif len(plot_coord) > 1 and "mean" in stats_results:
                    if plot_dim == "range":
                        ax.scatter(stats_results["mean"], x_plot_values, color="#1565c0", alpha=0.8, edgecolors="none")
                        ax.set_ylabel("Altitude (m)")
                        ax.set_xlabel(var_name)
                        ax.grid(True, linestyle="--", alpha=0.6)
                        ax.set_title(f"{var_name} Scatter - {timeframe_key}")
                        ax.set_ylim(x_plot_values[0], x_plot_values[-1])
                        xmin, xmax = cls.get_robust_limits(stats_results["mean"])
                        if xmin is not None and xmax is not None:
                            ax.set_xlim(xmin, xmax)
                    else:
                        ax.scatter(x_plot_values, stats_results["mean"], color="#1565c0", alpha=0.8, edgecolors="none")
                        ax.set_xlabel(plot_dim if plot_dim else "Index")
                        ax.set_ylabel(var_name)
                        ax.grid(True, linestyle="--", alpha=0.6)
                        ax.set_title(f"{var_name} Scatter - {timeframe_key}")
                        ax.set_xlim(x_plot_values[0], x_plot_values[-1])
                        ymin, ymax = cls.get_robust_limits(stats_results["mean"])
                        if ymin is not None and ymax is not None:
                            ax.set_ylim(ymin, ymax)
                else:
                    ax.text(0.5, 0.5, "Scatter plot not available for this dimension size", ha="center", va="center")

                if is_time_plot:
                    try:
                        unique_dates = np.unique([d.date() for d in x_plot_values])
                        if timeframe_key == "daily" or len(unique_dates) <= 1:
                            fmt = '%H:%M'
                        else:
                            fmt = '%m-%d %H:%M'
                    except Exception:
                        fmt = '%m-%d %H:%M'
                    ax.xaxis.set_major_formatter(mdates.DateFormatter(fmt))
                    fig.autofmt_xdate()

                if "Angstrom" in var_cfg.variable:
                    if plot_dim == "range":
                        ax.set_xlim(-5, 5)
                    else:
                        ax.set_ylim(-5, 5)
                plt.tight_layout()
                plt.savefig(fig_path, dpi=150)
                plt.close(fig)
                print(f"    Saved plot: {fig_path}")

    @classmethod
    def generate_single_dim_plots(
        cls,
        output_dir: str,
        tf: str,
        var_cfg: VariableConfig,
        sorted_clusters: List[str],
        cluster_data: Dict[str, List[float]],
        cluster_stats: Dict[str, Dict[str, float]]
    ) -> None:
        """Generate and save beautiful plots for single dimension timeline variables."""
        var_name = os.path.basename(var_cfg.variable)
        plot_types = var_cfg.plot_type
        stats_to_plot = var_cfg.stats

        if "355nm" in var_cfg.variable and "532nm" in var_cfg.variable:
            colors = {"mean": "violet", "median": "#ef6c00", "std": "#e1bee7"}
        elif "355nm" in var_cfg.variable:
            colors = {"mean": "blue", "median": "#ef6c00", "std": "#90caf9"}
        elif "532nm" in var_cfg.variable:
            colors = {"mean": "green", "median": "#ef6c00", "std": "#a5d6a7"}
        else:
            colors = {"mean": "#1a3a6b", "median": "#ef6c00", "std": "#7ec8e3"}

        for ptype in plot_types:
            fig_name = f"stats_{var_name}_{tf}_{ptype}.png"
            fig_path = os.path.join(output_dir, fig_name)

            fig, ax = plt.subplots(figsize=(10, 6))

            if ptype == "box":
                data_to_plot = [cluster_data.get(k, []) for k in sorted_clusters]
                plot_data = []
                plot_labels = []
                plot_positions = []

                for i, (k, d) in enumerate(zip(sorted_clusters, data_to_plot)):
                    if len(d) > 0:
                        plot_data.append(d)
                        plot_labels.append(k)
                        plot_positions.append(i + 1)

                if plot_data:
                    ax.boxplot(plot_data, positions=plot_positions, patch_artist=True,
                               boxprops=dict(facecolor="#90caf9", color="#1565c0"),
                               medianprops=dict(color="#d32f2f", linewidth=2),
                               showmeans=True, meanline=True,
                               meanprops=dict(color='#1a3a6b', linestyle='--', linewidth=1.5),
                               flierprops=dict(marker='o', markerfacecolor='#757575',
                                               markeredgecolor='#757575', markersize=4))

                    import matplotlib.lines as mlines
                    mean_handle = mlines.Line2D([], [], color='#1a3a6b', linestyle='--',
                                                linewidth=1.5, label='Mean')
                    median_handle = mlines.Line2D([], [], color='#d32f2f', linewidth=2, label='Median')
                    outlier_handle = mlines.Line2D([], [], marker='o', color='none',
                                                   markerfacecolor='#757575', markeredgecolor='#757575',
                                                   markersize=5, label='Outliers')
                    ax.legend(handles=[mean_handle, median_handle, outlier_handle], loc="upper right")

                    ax.set_xticks(range(1, len(sorted_clusters) + 1))
                    ax.set_xticklabels(sorted_clusters, rotation=45, ha="right")
                else:
                    ax.text(0.5, 0.5, "No data to plot", ha="center", va="center")

            elif ptype == "violin":
                data_to_plot = [cluster_data.get(k, []) for k in sorted_clusters]
                plot_data = []
                plot_labels = []
                plot_positions = []

                for i, (k, d) in enumerate(zip(sorted_clusters, data_to_plot)):
                    if len(d) > 0:
                        plot_data.append(d)
                        plot_labels.append(k)
                        plot_positions.append(i + 1)

                if plot_data:
                    ax.violinplot(plot_data, positions=plot_positions, showmeans=True, showmedians=True)
                    ax.set_xticks(range(1, len(sorted_clusters) + 1))
                    ax.set_xticklabels(sorted_clusters, rotation=45, ha="right")
                else:
                    ax.text(0.5, 0.5, "No data to plot", ha="center", va="center")

            elif ptype == "line":
                x_indices = range(len(sorted_clusters))
                for stat in stats_to_plot:
                    y_vals = [cluster_stats[k].get(stat, np.nan) for k in sorted_clusters]
                    color_val = colors.get(stat)
                    if color_val:
                        ax.plot(x_indices, y_vals, marker="o", label=stat.capitalize(), linewidth=2, color=color_val)
                    else:
                        ax.plot(x_indices, y_vals, marker="o", label=stat.capitalize(), linewidth=2)

                ax.set_xticks(x_indices)
                ax.set_xticklabels(sorted_clusters, rotation=45, ha="right")
                ax.legend(loc="best")

            elif ptype == "scatter":
                for i, k in enumerate(sorted_clusters):
                    vals = cluster_data.get(k, [])
                    if len(vals) > 0:
                        ax.scatter([i] * len(vals), vals, color="#1565c0", alpha=0.6, edgecolors="none")
                ax.set_xticks(range(len(sorted_clusters)))
                ax.set_xticklabels(sorted_clusters, rotation=45, ha="right")

            elif ptype == "histogram":
                all_vals = []
                for k in sorted_clusters:
                    all_vals.extend(cluster_data.get(k, []))
                if len(all_vals) > 0:
                    bins = min(20, max(5, int(np.sqrt(len(all_vals)))))
                    ax.hist(all_vals, bins=bins, color="#4caf50", alpha=0.7, edgecolor="black",
                            label=f"N = {len(all_vals)}")
                    ax.legend(loc="best")
                else:
                    ax.text(0.5, 0.5, "No data to plot", ha="center", va="center")

            ax.set_title(f"{var_name} - {tf} Timeline")
            ax.set_ylabel(var_name)
            ax.set_xlabel(tf.capitalize())
            ax.grid(True, linestyle="--", alpha=0.6)
            if ptype != "histogram" and "Angstrom" in var_cfg.variable:
                ax.set_ylim(-5, 5)
            plt.tight_layout()
            plt.savefig(fig_path, dpi=150)
            plt.close(fig)
            print(f"    Saved timeline plot: {fig_path}")


# ---------------------------------------------------------------------------
# Statistics Writer
# ---------------------------------------------------------------------------
class LppStatsWriter:
    """Writes statistical reports and NetCDF output files."""

    @staticmethod
    def save_normal_stats_netcdf_consolidated(
        output_dir: str,
        tf: str,
        var_cfg: VariableConfig,
        sorted_clusters: List[str],
        cluster_results: Dict[str, Tuple[Dict[str, np.ndarray], List[str], Dict[str, np.ndarray]]]
    ) -> None:
        """Write consolidated statistics for all timeframe clusters of a normal variable."""
        var_name = os.path.basename(var_cfg.variable)
        nc_path = os.path.join(output_dir, f"stats_{var_name}_{tf}.nc")

        first_cluster = sorted_clusters[0]
        first_stats, final_dims, first_coords = cluster_results[first_cluster]

        agg_dim = var_cfg.dim_stat
        is_dim_plot_equal = (agg_dim == var_cfg.plot_dim)
        is_1d_dim_plot_equal = (len(final_dims) == 1 and is_dim_plot_equal)

        if is_1d_dim_plot_equal:
            stat_dims = []
        elif is_dim_plot_equal:
            stat_dims = [d for d in final_dims if d != "ensemble_days"]
        else:
            stat_dims = [d for d in final_dims if d != agg_dim and d != "ensemble_days"]

        with nc.Dataset(nc_path, "w", format="NETCDF4") as out:
            out.description = (f"Consolidated LPP statistical outputs for variable '{var_name}' "
                               f"across all '{tf}' timeframe clusters")
            out.created = datetime.now(timezone.utc).isoformat()

            cluster_dim_name = tf + "_clusters"
            out.createDimension(cluster_dim_name, len(sorted_clusters))

            cvar = out.createVariable("cluster_names", str, (cluster_dim_name,))
            for i, name in enumerate(sorted_clusters):
                cvar[i] = name

            dim_sizes = {}
            if first_stats:
                first_stat_arr = list(first_stats.values())[0]
                for i, d in enumerate(stat_dims):
                    dim_sizes[d] = first_stat_arr.shape[i]

            for d in stat_dims:
                out.createDimension(d, dim_sizes.get(d, 1))

            for d in stat_dims:
                if d in first_coords:
                    size = dim_sizes.get(d, len(first_coords[d]))
                    coords = first_coords[d][:size]
                    cvar_d = out.createVariable(d, "f4", (d,))
                    cvar_d[:] = coords.astype("f4")
                    if d in ("range", "height"):
                        cvar_d.units = "m"

            target_dims = tuple([cluster_dim_name] + stat_dims)
            stats_requested = var_cfg.stats

            for stat_name in stats_requested:
                stacked_list = []
                for name in sorted_clusters:
                    if name in cluster_results and stat_name in cluster_results[name][0]:
                        arr = cluster_results[name][0][stat_name]
                        slices = tuple(slice(0, dim_sizes.get(d, 1)) for d in stat_dims)
                        stacked_list.append(arr[slices])
                    else:
                        shape = tuple(dim_sizes.get(d, 1) for d in stat_dims)
                        stacked_list.append(np.full(shape, np.nan))

                stacked_arr = np.ma.stack(stacked_list, axis=0)
                svar = out.createVariable(stat_name, "f4", target_dims, fill_value=np.nan)
                svar[:] = stacked_arr.filled(np.nan) if isinstance(stacked_arr, np.ma.MaskedArray) else stacked_arr
                svar.units = ""

        print(f"    Saved consolidated NetCDF: {nc_path}")

    @staticmethod
    def save_single_dim_stats_netcdf(
        output_dir: str,
        tf: str,
        var_cfg: VariableConfig,
        sorted_clusters: List[str],
        cluster_stats: Dict[str, Dict[str, float]]
    ) -> None:
        """Write calculated timeline statistics to a NetCDF file."""
        var_name = os.path.basename(var_cfg.variable)
        nc_path = os.path.join(output_dir, f"stats_{var_name}_{tf}.nc")

        with nc.Dataset(nc_path, "w", format="NETCDF4") as out:
            out.description = (f"LPP statistical outputs for single-dimension variable '{var_name}' "
                               f"across all times clustered by '{tf}'")
            out.created = datetime.now(timezone.utc).isoformat()

            dim_name = tf + "_clusters"
            out.createDimension(dim_name, len(sorted_clusters))

            cvar = out.createVariable("cluster_names", str, (dim_name,))
            for i, name in enumerate(sorted_clusters):
                cvar[i] = name

            stats_requested = var_cfg.stats
            for stat in stats_requested:
                stat_vals = [cluster_stats[name].get(stat, np.nan) for name in sorted_clusters]
                svar = out.createVariable(stat, "f4", (dim_name,), fill_value=np.nan)
                svar[:] = np.array(stat_vals, dtype="f4")
                svar.units = ""

        print(f"    Saved NetCDF: {nc_path}")


# ---------------------------------------------------------------------------
# Pipeline Helpers & Execution
# ---------------------------------------------------------------------------
class LppStatsPipeline:
    """Manages the full aggregation, analysis, and plotting pipeline."""

    def __init__(self, config: StatsConfig) -> None:
        self.config = config

    @staticmethod
    def is_single_dim_time_var(var_cfg: VariableConfig) -> bool:
        """Check if the variable is a timeline variable (1D time dimension)."""
        dim_stat = var_cfg.dim_stat
        plot_dim = var_cfg.plot_dim
        expected_dims = var_cfg.dimensions
        if expected_dims and len(expected_dims) != 1:
            return False
        return dim_stat == plot_dim and dim_stat is not None and "time" in dim_stat.lower()

    def run(self) -> None:
        """Run the statistics pipeline."""
        os.makedirs(self.config.output_path, exist_ok=True)

        print(f"Input Path: {self.config.input_path}")
        print(f"Output Path: {self.config.output_path}")
        print(f"Timeframes: {self.config.timeframe_stats}")

        days = LppDataFinder.discover_daily_data(self.config.input_path)
        if not days:
            print(f"{COLOR_RED}[error] No YYYYMMDD_LPP_OUT folders with NetCDF files found.{COLOR_RESET}")
            sys.exit(1)
        print(f"Found {len(days)} day folders with NetCDF data.")

        single_dim_vars = [v for v in self.config.variables if self.is_single_dim_time_var(v)]
        normal_vars = [v for v in self.config.variables if not self.is_single_dim_time_var(v)]

        for tf in self.config.timeframe_stats:
            print(f"\nProcessing timeframe: {tf}")

            # 1. Process 1D timeline variables
            if single_dim_vars:
                print(f"  Processing {len(single_dim_vars)} single-dimension time variable(s):")
                cache = DatasetCache()
                try:
                    has_synergy = LppVariableProcessor.check_synergy_group_exists(days, cache)
                    filtered_single_vars = LppVariableProcessor.filter_variables_for_group(
                        single_dim_vars, has_synergy
                    )

                    for var_cfg in filtered_single_vars:
                        var_path = var_cfg.variable
                        print(f"   - Timeline processing: {var_path}")

                        aggregated_data, stat_axis, final_dims, coord_values = (
                            LppVariableProcessor.slice_and_aggregate_variable(days, var_cfg, cache)
                        )
                        if aggregated_data is None:
                            continue

                        dim_stat = var_cfg.dim_stat
                        timestamps = coord_values[dim_stat]

                        # Group raw values into clusters
                        cluster_data = {}
                        for val, ts in zip(aggregated_data, timestamps):
                            if not np.ma.is_masked(val) and np.isfinite(val):
                                dt = datetime.fromtimestamp(ts, timezone.utc)
                                date_str = dt.strftime("%Y%m%d")
                                if tf == "daily":
                                    key = date_str
                                elif tf == "weekly":
                                    key = LppDataFinder.get_iso_week(date_str)
                                elif tf == "monthly":
                                    key = date_str[:6]
                                elif tf == "seasonal":
                                    key = LppDataFinder.get_season(date_str)
                                elif tf == "yearly":
                                    key = date_str[:4]
                                else:
                                    key = "all"
                                cluster_data.setdefault(key, []).append(float(val))

                        if not cluster_data:
                            continue

                        sorted_clusters = sorted(cluster_data.keys())

                        # Compute stats
                        cluster_stats = {}
                        for k in sorted_clusters:
                            vals = np.array(cluster_data[k])
                            stats_requested = var_cfg.stats
                            c_stat = {}
                            if "mean" in stats_requested:
                                c_stat["mean"] = float(np.mean(vals)) if len(vals) > 0 else np.nan
                            if "median" in stats_requested:
                                c_stat["median"] = float(np.median(vals)) if len(vals) > 0 else np.nan
                            if "std" in stats_requested:
                                c_stat["std"] = float(np.std(vals, ddof=1)) if len(vals) > 1 else 0.0
                            cluster_stats[k] = c_stat

                        LppStatsWriter.save_single_dim_stats_netcdf(
                            self.config.output_path, tf, var_cfg, sorted_clusters, cluster_stats
                        )
                        LppPlotter.generate_single_dim_plots(
                            self.config.output_path, tf, var_cfg, sorted_clusters, cluster_data, cluster_stats
                        )
                finally:
                    cache.close_all()

            # 2. Process multi-dimensional variables in clusters
            if normal_vars:
                groups = LppDataFinder.group_days_by_timeframe(days, tf)
                sorted_clusters = sorted(groups.keys())

                accumulation = {}

                for tf_key in sorted_clusters:
                    day_list = groups[tf_key]
                    print(f"  Group '{tf_key}' with {len(day_list)} day(s):")

                    cache = DatasetCache()
                    try:
                        has_synergy = LppVariableProcessor.check_synergy_group_exists(day_list, cache)
                        filtered_normal_vars = LppVariableProcessor.filter_variables_for_group(
                            normal_vars, has_synergy
                        )

                        for var_cfg in filtered_normal_vars:
                            var_path = var_cfg.variable
                            print(f"   - Processing variable: {var_path}")

                            aggregated_data, stat_axis, final_dims, coord_values = (
                                LppVariableProcessor.slice_and_aggregate_variable(day_list, var_cfg, cache)
                            )
                            if aggregated_data is None:
                                continue

                            stats_results = {}
                            stats_requested = var_cfg.stats

                            for stat in stats_requested:
                                if stat == "mean":
                                    stats_results[stat] = np.ma.mean(aggregated_data, axis=stat_axis)
                                elif stat == "median":
                                    stats_results[stat] = np.ma.median(aggregated_data, axis=stat_axis)
                                elif stat == "std":
                                    stats_results[stat] = np.ma.std(aggregated_data, axis=stat_axis, ddof=1)

                            accumulation.setdefault(var_path, {})[tf_key] = (
                                stats_results, final_dims, coord_values
                            )

                            LppPlotter.generate_plots(
                                self.config.output_path, tf_key, var_cfg, stats_results,
                                coord_values, aggregated_data, final_dims, stat_axis
                            )
                    finally:
                        cache.close_all()

                for var_cfg in normal_vars:
                    var_path = var_cfg.variable
                    if var_path in accumulation and len(accumulation[var_path]) > 0:
                        var_clusters = sorted(accumulation[var_path].keys())
                        LppStatsWriter.save_normal_stats_netcdf_consolidated(
                            self.config.output_path, tf, var_cfg, var_clusters, accumulation[var_path]
                        )

        print("\nStatistical analysis completed successfully.")


# ---------------------------------------------------------------------------
# Main Execution Entrypoint
# ---------------------------------------------------------------------------
def main() -> None:
    parser = argparse.ArgumentParser(description="LPP Statistical Analysis Script")
    parser.add_argument("config", nargs="?", default="stats_config.conf", help="Path to config file.")
    args = parser.parse_args()

    config_path = os.path.abspath(args.config)
    print(f"Reading configuration: {config_path}")

    try:
        config = ConfigParser.parse(config_path)
    except Exception as e:
        print(f"{COLOR_RED}[error] Failed to parse config file: {e}{COLOR_RESET}")
        sys.exit(1)

    pipeline = LppStatsPipeline(config)
    pipeline.run()


if __name__ == "__main__":
    main()