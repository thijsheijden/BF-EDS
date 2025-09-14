# This script generates Parquet files consisting of a single column of integer values with the specified settings
import argparse
import os

import pandas as pd
from enum import Enum
import numpy as np
import shutil

row_counts = [(125000, "1MB"), (6250000, "50MB"), (12500000, "100MB"), (62500000, "500MB"), (125000000, "1GB")]

for row_count in row_counts:
    # Determine the range of values per file
    rng = np.random.default_rng()
    values = rng.integers(low=0, high=9223372036854775806, size=row_count[0], dtype=np.int64)

    # Create and write Parquet file with single column consisting of these values
    df = pd.DataFrame({'value': values})
    df.to_parquet(f'{row_count[1]}.parquet', index=False)
