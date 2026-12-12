# Silo Command-Line and Interactive Tools

Silo includes tools for inspecting scientific data files textually.
These are the `browser` and `silex` tools.
Because `silex` requies a Qt GUI and supporting libraries, it is not always available in a given Silo installation whereas Silo's `browser` tool is always available unless explicitly disabled during configuration.
Silo's `browser` can also compare and edit objects in files.

## The Silo Browser

The `browser` utility provides an interactive command interpreter, almost like a *shell* for Silo files.
It can print objects, inspect their types and components, compare objects and modify existing data.

:::{tip}
Be sure to also consider whether Silo's [Python interface](python.md#python-interface) is perhaps a better tool for your needs than Silo's browser.
:::

### Invoking browser

```sh
browser example.silo
browser first.silo second.silo
browser --help
```

Files on the command line are associated with browser symbols `$1`, `$2`, etc.
Most commands operate on `$1` by default.
Files are opened read-only by default; use `-W` (or `--writeable`) to request write access.

Some useful command-line options are:

| Option | Purpose |
| --- | --- |
| `-h`, `--help` | Display usage information |
| `-V`, `--version` | Display browser version |
| `-q`, `--quiet` | Reduce informational output |
| `-l 1`, `--lowlevel=1` | Display stored object components |
| `-W`, `--writeable` | Request write access |
| `-e EXPR`, `--eval=EXPR` | Evaluate an expression; repeat for multiple expressions |
| `--proper-exit-code` | Request nonzero exit status on errors |
| `--enable-malformed-checks` | Enable Silo's malformed-object read checks |
| `-c`, `--checksums` | Enable checksum checking where supported |

Use `browser --help` for the full list supported by the installed version.
At the browser prompt, `help`, `help func`, `help operators` and `help diff` provide additional information.

### Navigating and inspecting Silo files

The examples below use illustrative object names; substitute names from your own file.
Commands in a browser code block are entered at the browser prompt, not at the shell.

```text
ls
pwd
cd /domain_0
ls
mesh
typeof mesh
mesh.dims
mesh.dims[0]
mesh.dims[0:2]
cd /
```

`ls` groups objects by type; `cd` changes the current directory within the file.
Typing an object name displays its value.
`typeof` displays the type and array dimensions of an expression.
The dot operator selects a structure member, and brackets select zero-based array elements or inclusive ranges.
For multidimensional arrays, selectors can be separated by commas, as in `qv.vals[0,100:199]`.

To limit large print outs:

```text
$truncate = 20
$trailing = 5
```

Set `$truncate = nil` to restore full output.
Use `quit` to exit.

### Comparing Silo files

Open two files and use the built-in `diff` command.

```sh
browser original.silo edited.silo
```

```text
diff
diff $1.cycle $2.cycle
$diff = {brief}
diff
```

With no arguments, `diff` compares the files supplied on the command line, recursively comparing directory contents.
With two arguments it compares the specified objects.
The `brief` mode reports differing objects without printing all their data; `detail` reports details and `summary` summarizes differences.
The `two_column` option requests side-by-side detailed output.

For numerical comparisons, `-A` and `-R` set absolute and relative tolerances.
The `-E` option excludes named objects or patterns from recursive comparisons, for example:

```sh
browser -A 1e-6 -E 'cycle,*_list' -e diff original.silo edited.silo
```

### Editing Silo files

Editing is useful for correcting metadata, changing existing numerical data, redirecting object references and preparing controlled test cases.
It is not a replacement for the Silo write API when creating new meshes or restructuring a file.

:::{warning}
Make a backup before editing.
Browser writes changes to the file and does not guarantee that related objects remain consistent.
Changing dimensions, counts, datatypes or references without updating related data can produce malformed objects.
Work on a copy, and verify changes before using the edited file in another application.
:::

Start with a copy and explicitly request write access:

```sh
cp original.silo edited.silo
browser -W edited.silo
```

The assignment operator (`=`) can change an existing primitive variable or a stored component of a generic object (`DBobject`).
It also assigns `browser` internal variables; assigning an unknown symbol does not create a new database object.
Use `ls` and `typeof` to establish that the target exists and has the expected type.

For example, if the file contains a scalar variable named `cycle` and an array named `u_data`:

```text
cycle
cycle = 49
cycle
typeof u_data
u_data[5] = 0
u_data[10:19] = 0
```

Assigning a scalar to an array selection fills that selection with the scalar.
For a multidimensional array, a single index can select an entire slice rather than one scalar.
Use selectors appropriate to the displayed type.
String assignments to standalone database variables are constrained by the original storage length; longer strings can be truncated.
Stored string components of generic objects are handled differently.

### Understanding high- and low-level object representations

Normally, `browser` reads an object through the corresponding high-level Silo API, such as `DBGetQuadvar()`.
The resulting structure describes the logical object, including data read from other stored components.
It is not necessarily a one-to-one representation of what is stored in the file.

Use low-level mode to inspect and edit the stored representation:

```sh
browser -W -l 1 edited.silo
```

Alternatively, set `$lowlevel = 1` at the prompt.
At this level, `browser` exposes the named components of a `DBobject` in a more convenient form.
Level 2 also exposes the underlying component-name and storage-name arrays; level 3 exposes the raw generic representation.
Do not directly edit those bookkeeping arrays.

For an illustrative quadvar named `d`, inspect the object before assigning a component:

```text
d
d.cycle
d.cycle = 49
```

This assignment is appropriate only if the displayed component is an independently stored integer.
If it is a reference to a separate variable, inspect that variable and decide whether to edit its value or change the reference.
Changing a shared variable may affect multiple objects.

PDB and HDF5 need not store the same logical object in the same way.
For example, PDB may store an array as a separate named variable and expose its path in a generic object, while HDF5 may expose some metadata arrays directly as components.
Names and representations can also vary with Silo versions.
Always inspect the actual low-level object rather than assuming that a high-level structure member has the same stored representation.

If a component contains a reference to a separately stored array, a string assignment can redirect it.
For example, if a material object's `matnames` component is a reference and `/arrs/strsB` is a suitable replacement:

```text
cd /mat_objs
material_names_colors
material_names_colors.matnames = "/arrs/strsB"
```

Ensure the replacement has the expected type, length and meaning.
This syntax is also used by Silo's malformed-object tests to deliberately create inconsistent objects; the assignment itself does not establish that the replacement is valid.

### Automating operations with `browser`

Multiple `-e` options are evaluated in order, after initialization, and browser exits instead of entering interactive mode.
Quote expressions to protect them from shell expansion.

```sh
browser -q --proper-exit-code -W -l 1 \
    -e 'cd /domain_0' \
    -e 'd.cycle = 49' \
    -e 'd.cycle' edited.silo
```

This example assumes that `d.cycle` is an editable integer component.
Use `--proper-exit-code` when scripting so errors can be detected by the calling shell.
Reopen the file in a separate process to verify persisted changes:

```sh
browser --proper-exit-code --enable-malformed-checks \
    -e 'cd /domain_0' -e 'd' edited.silo
browser -e diff original.silo edited.silo
```

The startup file `~/.browser_rc` can customize browser settings.
Use `-f /dev/null` on Unix-like systems to suppress startup-file commands when reproducibility is important.

### Repairing malformed objects

Silo 4.12.2 and newer can report `E_MALFORMED` when reading inconsistent objects.
See [Malformed file objects](globals.md#malformed-file-objects) for the library behavior.

Browser disables these checks by default to facilitate inspection and repair, but unchecked high-level reads can fail, crash or hang.
Prefer low-level inspection of suspect objects and avoid unchecked high-level reads of untrusted files.

A repair workflow is:

1. Preserve the original file and work on a copy.
2. Identify the failing object using browser with `--enable-malformed-checks`.
3. Inspect its stored components using `-l 1`.
4. Determine the correct values from the underlying data, related objects or the producing application.
5. Edit only the necessary components using `-W -l 1`.
6. Reopen the file with checks enabled and verify the object and related data; compare against the original where safe.

For example, if independent evidence establishes that a material object's stored `ndims` should be 2:

```sh
browser -W -l 1 -e 'cd /mat_objs' -e 'material.ndims=2' edited.silo
browser --enable-malformed-checks --proper-exit-code \
    -e 'cd /mat_objs' -e material edited.silo
```

Do not infer the correct dimensionality merely from the error message.
A successful checked read does not prove that the scientific data are correct.
If the intended values cannot be established, regenerate the file with a corrected writer when possible.

### Subtle browser differences between PDB and HDF5 driver

There are a few subtle differences in the way the same object appears in browser from the PDB and HDF5 drivers.
In particular, by default the HDF5 driver stores all of its low-level array objects in `/.silo` subdirectory with successive names such as `#000012`, `#000013`, etc.
If a Silo data producer uses *friendly* HDF5 names (e.g. [`DBSetFriendlyHDF5Names`](globals.md#dbsetfriendlyhdf5namesfile)), then the individual array (HDF5 dataset) objects will have more easily inferred names and will be in the same directory as the high-level object referencing them.

In any event, to edit HDF5 array members of Silo objects, one must first inspect the object with `$lowlevel=1` to see which `/.silo/#xxxxxx` low-level arrays are involved.
Then, the associated low-level array object can be edited similarly to what is shown below.

In the example below, a `DBmultimatspecies` object named `MSPECIES` is to be edited.
First, the object is printed in `$lowlevel=1` mode.


```sh
> $lowlevel=1
                                 = 1
> MSPECIES
                                 = struct
name                             =    "MSPECIES"
type                             =    "multimatspecies"
nspec                            =    8
blockorigin                      =    1
grouporigin                      =    1
time                             =    0
dtime                            =    0
nmat                             =    7
specnames                        =    "/.silo/#000010"
nmatspec                         =    "/.silo/#000011"
matname                          =    "MMATERIAL"
species_names                    =    "/.silo/#000012"
speccolors                       =    "/.silo/#000013"
```

Now, lets print specifically, the `nmatspec` component array object...

```sh
> cd /.silo
> #000011
[0]                              = {0, 0, 0, 0, 0, 0, 0}

```

There is an error here.
The data producer failed to indicate the number of species in each material and instead wrote an array indicating that number is zero for all material species.
Suppose we want that data to be `{1,1,2,2,3,2,5}`.
To do this, we edit the file using...

```sh
cd /.silo
#000011 = {1,1,2,2,3,2,5}
```

:::{warning}
Edits of *existing* items can only maintain or decrease size
:::

In the above example, suppose the `matname` member was incorrect and should have had value `THEMATERIAL`.
It is not possible to edit the file to correct this problem because that edit requires more space in the file (for the extra characters in the name in this example).

Edits can only overwrite existing data.
Edits cannot *increase* the size of any object.

In many cases, if a component array of an object needs to be changed *and* that change requires a *larger* array, the solution is to create a new array in the file and then *point* the related object's component at the new array.
For example, suppose in the above example for `MSPECIES`, the `nmatspec` member needed to be an array of 10 values instead of 7?

```sh
> write new_array int {1,1,2,2,3,2,5,3,2,3}
                                 = (1 1 2 2 3 2 5 3 2 3)
> MSPECIES.nmatspec="new_array"
                                 = "new_array"
> MSPECIES
                                 = struct
name                             =    "MSPECIES"
type                             =    "multimatspecies"
nspec                            =    8
blockorigin                      =    1
grouporigin                      =    1
time                             =    0
dtime                            =    0
nmat                             =    7
specnames                        =    "/.silo/#000010"
nmatspec                         =    "new_array"
matname                          =    "MMATERIAL"
species_names                    =    "/.silo/#000012"
speccolors                       =    "/.silo/#000013"
```

Finally, if the data to be edited is just a few entries in an otherwise very large array, use array slicing.
For example, suppose `nodelist` is an array of 10,000 ints and only entries 34,35,36 and 37 need editing.

```sh
> nodelist[34:37] = {222,223,224,225}
                                 = (222 223 224 225)
```

## The Silo Validate Tool

There is also a tool named `silo_validate` which will recursively read every object in a Silo file to confirm no object generates an `E_MALFORMED` malformed object error. 
The tool produces a listing of all the objects it reads and for each object whether the read succeeded or failed.
At the end of a run on a given file, it also reports a summary of number of objects that `Passed` and `Failed` malformed checks.

## The Silex Graphical Browser

Silex provides a graphical interface for exploring Silo files, including directory trees, objects and array values.
It is a Qt-based tool and may not be available in every Silo installation.
When installed, launch it with:

```sh
silex example.silo
```

Use the command-line browser for the editing and scripting operations described above.

## The Silock Utility

The `silock` utility scans a Silo file for NaN and infinity floating-point data.
Its help recommends using it on the same class of platform on which the data was generated.

```sh
silock -help
silock example.silo
silock -q example.silo
```

The `-q` option reports only bad values and exits at the first occurrence.
The `-progress` option disables progress display.
Silock is not a general validator of Silo object consistency.
