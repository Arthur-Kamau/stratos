# Stratos Utility Scripts

- **install.sh** - Installation script
- **test-all.sh** - Examples suite: runs every project under `examples/` against `examples/SUITE.txt`
- **test-lang.sh** - Language conformance suite: runs the cases in `tests/lang/`
- **reorganize.sh** - Project reorganization script (this script)

## Usage

```bash
# Install Stratos
./scripts/install.sh

# Run tests
./scripts/test-all.sh

# Run tests with verbose output
./scripts/test-all.sh -v
```
