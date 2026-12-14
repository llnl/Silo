# Error Handling and Global Library Behavior

The functions described in this section of the Silo manual, are those that effect behavior of the library, globally, for any file(s) that are or will be created or opened.
These include such things as error handling, requiring Silo to do extra work to warn of and avoid overwrites, to compute and warn of checksum errors and to compress data before writing it to disk.

## Global and File-level variants

Some behaviors have both *file* level and *global* variants.
For example, see [`DBSetAllowOverwrites()`](#dbsetallowoverwrites) and [`DBSetAllowOverwritesFile()`](#dbsetallowoverwritesfile).

When a file is *opened* or *created*, it *inherits* whatever the library's *global* settings are.
However, a file's settings can be adjusted independently from the library's global settings by calling the equivalent `DBSetXxxFile()` methods.

## Malformed file objects

:::{danger}
By default, Silo 4.12.2 and newer may reject malformed file objects older versions could read.
The situation is somewhat analogous to a newer compiler failing to compile code that older compilers accepted.

In most cases, `E_MALFORMED` during any `DBGetXxx()` method indicates a legitimate bug in how the object is stored in the file.
Where reasonably possible, the right action is to correct the malformed objects, sometimes by simply [editing the file with Silo's browser](tools.md#editing-silo-files).

When correction is not reasonably possible, or when the problem is in Silo's malformed object detection logic itself, callers can disable these checks using [`DBSetDisableMalformedChecks()`](#dbsetdisablemalformedchecks) or [`DBSetDisableMalformedChecksFile()`](#dbsetdisablemalformedchecksfile).

Disabling checks can expose applications to memory safety and security vulnerabilities.
As a best practice, checks should be disabled only for reads of the specific affected objects and restored immediately afterward.
:::

In version 4.12.2, a new error code was introduced, `E_MALFORMED`.
This error condition indicates an object *read* from a file is malformed (e.g. inconsistent or corrupted) in some way.
For example, the `dims[]` member of a node-centered `DBquadvar` object may have value `{20,20}` indicating it should have 400 values.
However, maybe the associated problem-sized array of values does not contain 400 values.
Or, maybe the `datatype` member indicates the values are of type `double` but the associated problem-sized array of values is really of type `float`.

Malformed objects can be problematic because they can lead to memory errors and security vulnerabilities.
In most cases, detecting a malformed object requires very little computational work and so should not impact read performance.
In rare cases for objects with complex indexing schemes (like a `DBmrgtree` object), ensuring the object is not malformed may involve problem-sized work.

Silo's *write* interface does very little to *prevent* a writer from creating malformed objects.
All of the work to detect and flag malformed objects is done in the read interface.
The reason for this is that even if a writer constructs perfectly valid objects, there is a chance a third party can corrupt objects after the writer is done with the file.
In fact, Silo's browser can be used to edit an existing, valid file object to corrupt it and turn it into a malformed object.
For example, Silo's browser can be used to change the value of the `datatype` member of a `DBucdvar`.
Consequently, adding a bunch of logic to the *write* interface to prevent malformed objects from being created does little to protect Silo applications from third parties editing and corrupting Silo objects.

The `E_MALFORMED` error code can be produced only during read operations.
In rare cases, a malformed file object can lead to an `E_CALLFAIL` error condition instead of `E_MALFORMED`.
In addition, when malformed file objects are encountered, Silo is not always able to fully clean up memory that was allocated as the read progressed.
So, in rare cases, Silo may leak memory during a malformed object read.

A critical aspect of Silo's performant design is to avoid problem-sized work whenever possible and instead delegate this work to the caller.
For complicated silo objects (e.g. `DBmrgtree`, `DBmaterial` with mixing, etc.), new methods to *validate* the objects have been introduced.
Readers may, at their discretion, use these methods to check objects obtained in the read interface.
However, these methods necessarily involve problem-sized work and so are not done by Silo automatically.

This feature has been thoroughly tested across files written by previous versions of Silo.
However, there is always a chance that something was missed and the new malformed object validation logic prevents reading an object from Silo files that it otherwise should be able to read.
There is also a chance that not all memory corrupting issues have been caught in this update.

It is conceivable a new global library behavior could be introduced to a) disable malformed object checking and b) enable post-read, problem-sized object validation as Silo reads objects and before returning them to the caller.

{{ EndFunc }}

## `DBErrfuncname()`

* **Summary:** Get name of error-generating function

* **C Signature:**

  ```
  char const *DBErrfuncname (void)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Returned value:**

  `DBErrfuncname` returns a `char const *` containing the name of the function that generated the last error.
  It cannot fail.

* **Description:**

  The `DBErrfuncname` function is used to find the name of the function that generated the last Silo error.
  It is implemented as a macro.
  The returned pointer points into Silo private space and must not be modified or freed.

{{ EndFunc }}

## `DBErrno()`

* **Summary:** Get internal error number.

* **C Signature:**

  ```
  int DBErrno (void)
  ```

* **Fortran Signature:**

  ```
  integer function dberrno()
  ```

* **Returned value:**

  `DBErrno` returns the internal error number of the last error.
  It cannot fail.

* **Description:**

  The `DBErrno` function is used to obtain the number of the last Silo error message.
  It returns the value of `db_errno`, a publicly available Silo library global variable.

{{ EndFunc }}

## `DBErrString()`

* **Summary:** Get error message.

* **C Signature:**

  ```
  char const *DBErrString (void)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Returned value:**

  `DBErrString` returns a `char const *` containing the last error message.
  It cannot fail.

* **Description:**

  The `DBErrString` function is used to find the last Silo error message.
  It is implemented as a macro.
  The returned pointer points into Silo private space and must not be modified or freed.

{{ EndFunc }}

## `DBShowErrors()`

* **Summary:** Set the error reporting mode.

* **C Signature:**

  ```
  void DBShowErrors (int level, void (*func)(char*))
  ```

* **Fortran Signature:**

  ```
  integer function dbshowerrors(level)
  ```


* **Arguments:**

  Arg name | Description
  :---|:---
  `level` | Error reporting `level`. One of `DB_ALL`, `DB_ABORT`, `DB_TOP`, or `DB_NONE`.
  `func` | Function pointer to an error-handling function.


* **Returned value:**

  `DBShowErrors` returns nothing (void).
  It cannot fail.

* **Description:**

  The `DBShowErrors` function sets the `level` of error reporting done by Silo when it encounters an error.
  The following table describes the action taken upon error for different values of `level`.

  Ordinarily, error reporting from the driver (e.g. HDF5 or PDB) library is disabled.
  However, `DBShowErrors` can also control the behavior of error reporting from the driver library.

  Error level value|Error action
  :---|:---
  `DB_ALL`|Show all errors, beginning with the (possibly internal) routine that first detected the error and continuing up the call stack to the application.
  `DB_ALL_AND_DRVR`|Same as `DB_ALL` but also show error messages generated by the underlying driver library (PDB or HDF5).
  `DB_ABORT`|Same as `DB_ALL` except abort is called after the error message is printed.
  `DB_TOP`|(Default) Only the top-level Silo functions issue error messages.
  `DB_NONE`|The library does not handle error messages. The application is responsible for checking the return values of the Silo functions and handling the error.

   For the HDF5 driver, when `level` is set to `DB_ALL_AND_DRVR`, this has the effect of calling [`H5Eset_auto((H5E_auto1_t) H5Eprint1, stderr)`](https://docs.hdfgroup.org/hdf5/develop/group___h5_e.html#title25) in the HDF5 library.

{{ EndFunc }}

## `DBErrlvl()`

* **Summary:** Return current error level setting of the library

* **C Signature:**

  ```
  int DBErrlvl(void)
  ```

* **Fortran Signature:**

  ```
  int dberrlvl()
  ```

* **Returned value:**

  Returns current error level of the library.
  Cannot fail.

{{ EndFunc }}

## `DBErrfunc()`

* **Summary:** Get current error function set by DBShowErrors()

* **C Signature:**

  ```
  void (*func)(char*) DBErrfunc(void);
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Description:**

  Returns the function pointer of the current error function set in the most recent previous call to `DBShowErrors()`.
  Testing whether we can type into this page and save it.

{{ EndFunc }}

## `DBVariableNameValid()`

* **Summary:** check if character string represents a valid Silo variable name

* **C Signature:**

  ```
  int DBValidVariableName(char const *s)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `s` | The character string to check

* **Returned value:**

  non-zero if the given character string represents a valid Silo variable name; zero otherwise

* **Description:**

  This is a convenience function for Silo applications to check whether a given variable name they wish to use will be considered valid by Silo.

  The only valid characters that can appear in a Silo variable name are all alphanumeric characters (e.g. `[a-zA-Z0-9]`) and the underscore (e.g. `'_'`).
  If a candidate variable name contains any characters other than these, that variable name is considered invalid.
  If that variable name is ever used in a call to create an object in a Silo file, the call will fail with error `E_INVALIDNAME`.

{{ EndFunc }}

## `DBVersion()`

* **Summary:** Get the version of the Silo library.

* **C Signature:**

  ```
  char const *DBVersion (void)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Returned value:**

  `DBVersion` returns the version as a character string.

* **Description:**

  The `DBVersion` function determines what version of the Silo library is being used in the calling executable and returns that version in string form.
  The returned string should **not** be free'd by the caller.

{{ EndFunc }}

## `DBVersionDigits()`

* **Summary:** Return the integer version digits of the library

* **C Signature:**

  ```
  int DBVersionDigits(int *Maj, int *Min, int *Pat, int *Pre);
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `Maj` | Pointer to returned major version digit
  `Min` | Pointer to returned minor version digit
  `Pat` | Pointer to returned patch version digit
  `Pre` | Pointer to returned pre-release version digit (if any)

* **Returned value:**

  Returns 0 on success, -1 on failure..

* **Description:**

  The `DBVersionDigits` function determines what version of the Silo library is being used in the calling executable and returns the version digits.

{{ EndFunc }}

## `DBVersionGE()`

* **Summary:** Greater than or equal comparison for version of the Silo library

* **C Signature:**

  ```
  int DBVersionGE(int Maj, int Min, int Pat)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `Maj` | Integer, major version number
  `Min` | Integer, minor version number
  `Pat` | Integer, patch version number

* **Returned value:**

  One (1) if the version number of the library the calling executable is using is greater than or equal to the version number specified by Maj, Min, Pat arguments, zero (0) otherwise.

* **Description:**

  This function is the run-time equivalent of the [`DB_VERSION_GE`](#db-version-ge) macro.

{{ EndFunc }}

## `DBDriverVersion()`

* **Summary:** Get version information for underlying driver library

* **C Signature:**

  ```
  int DBDriverVersion(int driver, int *Maj, int *Min, int *Pat)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `driver` | `int`, Id of driver for which version information is needed
  `Maj` | `int*`, major version number if non-NULL
  `Min` | `int*`, minor version number if non-NULL
  `Pat` | `int*`, patch version number if non-NULL

* **Returned value:**

  0 on success and -1 on failure.

* **Example:**

  ```
  int maj;
  DBDriverVersion(DB_PDBP, &maj, 0, 0); /* obtain PDB library version for PDB Proper driver */
  ```

* **Description:**

  For the PDB driver, the PDB library has only a single version number, `PDB_SYSTEM_VERSION`.
  That value is returned in `*maj` if `maj` is non-NULL and the other arguments are never touched.
  If Silo is configured with PDB Proper driver enabled, the value returned will be whatever it is for the PDB library used.
  For the HDF5 driver, the major, minor and release version digits for the HDF5 library the current installation is compiled with are returned.
  The method can fail if the driver for which version information is requested is not enabled in the current installation.

{{ EndFunc }}

## `DBSetAllowOverwrites()`
## `DBSetAllowOverwritesFile()`

* **Summary:** Allow library to over-write existing objects in Silo files

* **C Signature:**

  ```
  int DBSetAllowOverwrites(int allow)
  int DBSetAllowOverwritesFile(DBfile *dbfile, int allow)
  ```

* **Fortran Signature:**

  ```
  integer function dbsetovrwrt(allow)
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which the over-write property is desired.
  `allow` | Integer value controlling the Silo library's overwrite behavior. A non-zero value sets the Silo library to permit overwrites of existing objects. A zero value disables overwrites. By default, Silo does **not** permit overwrites.

* **Returned value:**

  Returns the previous setting of the value.

* **Description:**

  By default, Silo permits a caller to over-write existing objects in a Silo file.
  However, overwrites are supported in Silo only when the new object involves individual member data that is no bigger than the original member data.
  If this condition is violated (which is sometimes difficult to predict), then behavior is undefined and will likely lead to corrupted data.

  If you suspect you have a case where unintended overwrites are occurring, it can be useful to turn off overwrites.
  Then, you can watch for any errors reported by the Silo library and determine if and where overwrites might be occurring.

  Note that there is currently a bug in the HDF5 driver where overwrites wind up orphaning existing data in the file rather than in fact overwriting that data.
  If the same object is overwritten many times, this could lead to unexpectedly large Silo files due to all the orphaned data.
  An HDF5 tool named [`h5repack`](https://docs.hdfgroup.org/hdf5/develop/_view_tools_edit.html) maybe useful in reclaiming that wasted space.

{{ EndFunc }}

## `DBGetAllowOverwrites()`
## `DBGetAllowOverwritesFile()`

* **Summary:** Get current setting for the allow overwrites flag

* **C Signature:**

  ```
  int DBGetAllowOverwrites(void)
  int DBGetAllowOverwritesFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgetovrwrt()
  ```

* **Returned value:**

  Returns the current setting for the allow overwrites flag of the library or the specified file

* **Description:**

  See [`DBSetAllowOverwrites`](#dbsetallowoverwrites) for a description of the meaning of this flag

{{ EndFunc }}

## `DBSetAllowEmptyObjects()`
## `DBSetAllowEmptyObjectsFile()`

* **Summary:** Permit the creation of empty silo objects

* **C Signature:**

  ```
  int DBSetAllowEmptyObjects(int allow)
  int DBSetAllowEmptyObjectsFile(DBfile *file, int allow)
  ```

* **Fortran Signature:**

  ```
  integer function dbsetemptyok(allow)
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which the empty object setting is desired.
  `allow` | Integer value indicating whether or not empty objects should be allowed to be created in Silo files. A zero value prevents callers from creating empty objects in Silo files. A non-zero value permits it. By default, the Silo library does **not** permit callers to create empty objects.

* **Returned value:**

  The previous setting of this value is returned.

* **Description:**

  For much of Silo's early history, the `"EMPTY"` keyword convention (see [`DBPutMultimesh()`](./parallel.md#dbputmultimesh)) was sufficient for dealing with cases where callers needed to create multiple, related multi-block objects with missing blocks.
  In fact, in many cases this convention was sufficient for combining variables which by and large existed on different collections of blocks on a common multi-block mesh.

  More recently, the need has arisen for the Silo library to permit callers to instantiate within Silo files actual empty objects; that is Silo objects with no problem-sized data associated with them.
  For example, a point mesh with no points or a ucd variable with no variable arrays.
  This requirement has been driven by the need to scale to larger problems and the use of nameschemes (see [`DBMakeNamescheme()`](./subsets.md#dbmakenamescheme)) in combination with meshes and variables with missing blocks.

  Historically, such an operation has been considered an error by the Silo library and creating such objects was prevented.
  But, that has been largely an overly cautious restriction in Silo to avert anticipated and not necessarily any real problems.
  `DBSetAllowEmptyObjects()` with a non-zero argument enables the Silo library to by-pass these checks.

{{ EndFunc }}

## `DBGetAllowEmptyObjects()`
## `DBGetAllowEmptyObjectsFile()`

* **Summary:** Get current setting for the allow empty objects flag

* **C Signature:**

  ```
  int DBGetAllowEmptyObjects(void)
  int DBGetAllowEmptyObjectsFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgetemptyok()
  ```

* **Arguments:**

  `None`

* **Description:**

  Get the current library setting for the allow empty objects flag.

{{ EndFunc }}

## `DBForceSingle()`

* **Summary:** Convert all datatype'd data read in read methods to type float

* **C Signature:**

  ```
  int DBForceSingle(int force)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `force` | Flag to indicate if forcing should be set or not. Pass non-zero to `force` single precision. Pass zero to **not** `force` single precision.

* **Returned value:**

  Zero on success.
  -1 on failure.

* **Description:**

  This setting is global to the whole library and effects subsequent read operations.

  If `force` is non-zero, then any `datatype`'d arrays are converted on read from whatever their native datatype is to float.
  A `datatype`'d array is an array that is part of some Silo object struct containing a `datatype` member which indicates the type of data in the array.
  For example, a `DBucdvar` struct has a `datatype` member to indicate the type of data in its `var` and `mixvar` arrays.
  Such arrays will be converted to `float` on read if `force` here is non-zero.
  However, a *clean* `DBmaterial` object with no mixed volume fraction arrays is *always* integer data.
  The `datatype` member for a `DBmaterial` object applies only to the mixed volume fraction data, `mix_vf`.
  So, for a *clean* `DBmaterial` object, its data will *never* be converted to float on read regardless of the `force` single status set here.
  For a truly mixed `DBmaterial` object, the `mix_vf` array will be returned as `float` if `force` here is 1, regardless of its datatype stored in the file.

  This function's original intention may have been to convert *only* double precision arrays to single precision on read.
  However, the PDB driver was apparently never designed that way and the PDB driver's behavior sort of established the defacto meaning of `DBForceSingle`.
  Consequently, as of Silo version 4.8 the HDF5 driver obeys these same semantics as well.
  Though, in fact the HDF5 driver was written to support the original intention of `DBForceSingle` and it worked in this (inconsistent with PDB driver) fashion for many years before real problems with it were encountered.

  This method is typically used by downstream, post-processing tools to reduce memory requirements.
  In most cases, `datatype`'d data in Silo files is floating point data often in double precision.
  In these circumstances, forcing single precision has the effect of reducing the memory requirements by a factor of 2.
  By default, Silo does not have single precision forcing enabled.

  It might be nice for data producers to also use this method during write.
  That would be a potentially useful enhancement request because it alleviates software developers from having to write the conversion code before handing to Silo.

{{ EndFunc }}

## `DBGetDatatypeString()`

* **Summary:** Return a string name for a given Silo datatype

* **C Signature:**

  ```
  char *DBGetDatatypeString(int datatype)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `datatype` | One of the Silo datatypes (e.g.`DB_INT`,`DB_FLOAT`,`DB_DOUBLE`, etc.)

* **Returned value:**

  A pointer to a newly allocated string representing the data type name.
  The caller must free the returned string.

* **Description:**

  Obtain the string name of a given Silo `datatype`.
  Caller is responsible for freeing the returned string.

{{ EndFunc }}

## `DBSetDataReadMask2()`
## `DBSetDataReadMask2File()`

* **Summary:** Selectively disable read of problem-sized parts of objects

* **C Signature:**

  ```
  unsigned long long DBSetDataReadMask2(unsigned long long mask)
  unsigned long long DBSetDataReadMask2File(DBfile *dbfile, unsigned long long mask)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | the file whose read mask is to be set.
  `mask` | The `mask` to use to read data. This is a bit vector of values that define whether each data portion of the various Silo objects should be read.

* **Returned value:**

  DBSetDataReadMask2 returns the previous data read mask.

* **Description:**

  `DBSetDataReadMask2` replaces the now obsolete `DBSetDataReadMask`.

  The `DBSetDataReadMask2` allows the user to set the `mask` that's used to read various large (e.g. problem-sized) data components within Silo objects.

  Most Silo objects involve a combination of (small) metadata portion and a (potentially very large) data portion.
  The data portion is that part of the object that consists of pointers to potentially large arrays of data.
  These arrays are typically problem-sized but in any event require (a lot) of additional I/O and memory to read.
  By default, the read `mask` is set to `DBAll` meaning that *everything* is read on every object.

  Setting the data read `mask` allows for a `DBGetXxx()` call to return only part of the associated object's data.
  With the data read `mask` set to `DBAll`, subsequent calls to `DBGetXxx()` functions return all data.
  With the data read `mask` set to `DBNone`, they return only the metadata.
  The `mask` is a bit vector specifying which parts of the potentially problem-sized object should be read.

  A special case is found in the `DBCalc` flag.
  Sometimes data is not stored in the file, but is instead calculated from other information.
  The `DBCalc` flag controls this behavior.
  If it is turned off, the data is not calculated.
  If it is turned on, the data is calculated.

  The values that `DBSetDataReadMask` takes as the `mask` parameter are binary-or'ed combinations of the values shown in the following table:

  Mask bit|Meaning
  :---|:---
  `DBAll`|All data values are read. This value is identical to specifying all of the other `mask` bits or'ed together, setting all of the bit values to 1.
  `DBNone`|No data values are read. This value sets all of the bit values to 0.
  `DBCalc`|If data is calculable, calculate it. Otherwise, return `NULL` for that part.
  `DBMatMatnos`|Material numbers (matnos) read by `DBGetMaterial`.
  `DBMatMatnames`|Material names (matnames) read by `DBGetMaterial`.
  `DBMatMatlist`|Zone-by-zone material list read by `DBGetMaterial`.
  `DBMatMixList`|Mixed material information read by `DBGetMaterial`.
  `DBCurveArrays`|Data values of curves read by `DBGetCurve`.
  `DBPMCoords`|Coordinate arrays read by `DBGetPointmesh`.
  `DBPVData`|Var data arrays read by `DBGetPointvar`.
  `DBQMCoords`|Coordinate arrays read by `DBGetQuadmesh`.
  `DBQVData`|Var data arrays read by `DBGetQuadvar`.
  `DBUMCoords`|Coordinate arrays read by `DBGetUcdmesh`.
  `DBUMFacelist`|Facelists of UCD meshes read by `DBGetUcdmesh`.
  `DBUMZonelist`|Zonelists of UCD meshes read by `DBGetUcdmesh`.
  `DBUVData`|Var data arrays read by `DBGetUcdvar`.
  `DBFacelistInfo`|Nodelists and shape info read by `DBGetFacelist`.
  `DBZonelistInfo`|Nodelist and shape info read by `DBGetZonelist`.
  `DBUMGlobNodeNo`|Global node numbers read by `DBGetUcdmesh`
  `DBZonelistGlobZoneNo`|Global zone numbers read by `DBGetUcdmesh`
  `DBMatMatcolors`|Material colors read by `DBGetMaterial` and `DBGetMultimat`
  `DBMMADJNodelists`|Adjacency nodelists read by `DBGetMultimeshadj`
  `DBMMADJZonelists`|Adjacency zonelists read by `DBGetMultimeshadj`
  `DBCSGMBoundaryInfo`|Boundary list read by `DBGetCsgmesh`
  `DBCSGMZonelist`|Zonelist read by `DBGetCsgmesh`
  `DBCSGMBoundaryNames`|Boundary names read by `DBGetCsgmesh`
  `DBCSGVData`|Var data arrays read by `DBGetCsgvar`
  `DBCSGZonelistZoneNames`|Zone names read by `DBGetCSGZonelist`
  `DBCSGZonelistRegNames`|Region names read by `DBGetCSGZonelist`
  `DBPMGlobNodeNo`|Global node numbers read by `DBGetPointmesh`
  `DBPMGhostNodeLabels`|Ghost node labels read by `DBGetPointmesh`
  `DBQMGhostNodeLabels`|Ghost node labels read by `DBGetQuadmesh`
  `DBQMGhostZoneLabels`|Ghost zone labels read by `DBGetQuadmesh`
  `DBUMGhostNodeLabels`|Ghost node labels read by `DBGetUcdmesh`
  `DBZonelistGhostZoneLabels`|Ghost zone labels read by `DBGetUcdmesh` and/or `DBGetZonelist`
  `DBMBNamesAndTypes`|Block names and types arrays in multi-block object get calls (`DBGetMultixxx()`). 
  `DBMBOptions`|Optional, block-count sized arrays read by multi-block get calls (`DBGetMultixxx()`.

  Use the `DBGetDataReadMask2` call to retrieve the current data read `mask` without setting one.

  By default, the data read `mask` is set to `DBAll`.
  The data read `mask` effects only the read portion of the Silo API.

{{ EndFunc }}

## `DBGetDataReadMask2()`
## `DBGetDataReadMask2File()`

* **Summary:** Get the current data read mask

* **C Signature:**

  ```
  unsigned long long DBGetDataReadMask2(void)
  unsigned long long DBGetDataReadMask2File(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Returned value:**

  `DBGetDataReadMask2` returns the current data read mask.

* **Description:**

  Note that `DBGetDataReadMask2` replaces the now obsolete `DBGetDataReadMask`.

  The `DBGetDataReadMask2` allows the user to find out what mask is currently being used to read the data within Silo objects.

  See [`DBSetDataReadMask2`](#dbsetdatareadmask2) for a complete description.

{{ EndFunc }}

## `DBSetEnableChecksums()`
## `DBSetEnableChecksumsFile()`

* **Summary:** Set flag controlling checksum checks

* **C Signature:**

  ```
  int DBSetEnableChecksums(int enable)
  int DBSetEnableChecksumsFile(DBfile *dbfile, int enable)
  ```

* **Fortran Signature:**

  ```
  integer function dbsetcksums(enable)
  ```


* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which the checksum property should be set
  `enable` | Integer value controlling checksum behavior of the Silo library. See description for a complete explanation.


* **Returned value:**

  Returns the previous setting for checksum behavior.

* **Description:**

  If checksums are enabled, whenever Silo writes data, it will compute checksums on the data in memory and store these checksums with the data in the file.
  Note that during a write call, in no circumstance will Silo re-read data written to confirm it was written correctly (e.g. it gets back what it wrote).
  In other words, Silo will not detect checksum errors on writes.
  It will detect checksum errors only on reads, only if checksums were actually computed and stored with the data when it was written and only when checksums are indeed enabled by the reader.

  If checksums are enabled, whenever Silo reads data *and* the data it is reading has checksums stored in the file, it will compute and compare checksums.
  If the checksums computed on read do not agree with the checksums stored in the file, the Silo call resulting in the data read will fail.
  The error, `E_CHECKSUM`, will be set (See [`DBShowErrors`](#dbshowerrors)).
  Note that because checksums are not checked on write, there is no foolproof way to detect whether a read has failed because the data was corrupted when it was originally written or because the read itself has failed.

  Checksum checks are supported *only* on the HDF5 driver.
  The PDB driver does not support checksum checks.
  Calling `DBCreate()` with checksumming enabled will fail if `DB_PDB` is specified as the driver.
  If checksumming is enabled while any PDB file is opened, the request for checksumming will be silently ignored by all attempts to write or read data from a PDB file.

  In the HDF5 driver, only the data that winds up in HDF5 datasets in the file is checksummed.
  In most applications, this represents more than 99% of all the data the client writes.
  However, it is important to note that when checksumming is enabled, not all data written by Silo is checksummed.
  Various bits of metadata is not checksummed.

  Finally, empirical results show that the resulting files are 1-5% larger and take about 1-5% longer to write when checksumming is enabled.
  This is due primarily to the fact that a different class of HDF5 dataset, called a chunked dataset, is required in order to enable checksumming.

{{ EndFunc }}

## `DBGetEnableChecksums()`
## `DBGetEnableChecksumsFile()`

* **Summary:** Get current state of flag controlling checksumming

* **C Signature:**

  ```
  int DBGetEnableChecksums(void)
  int DBGetEnableChecksumsFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgetcksums()
  ```


* **Returned value:**

  Zero if checksumming is not currently enabled.
  Non-zero if checksumming is currently enabled.

* **Description:**

  This function returns the current setting for the library-global flag controlling checksumming behavior.

{{ EndFunc }}

## `DBSetCompression()`
## `DBSetCompressionFile()`

* **Summary:** Set compression options for succeeding writes of Silo data

* **C Signature:**

  ```
  int DBSetCompression(char const *options)
  int DBSetCompressionFile(DBfile *dbfile, char const *options)
  ```

* **Fortran Signature:**

  ```
  integer function dbsetcompress(options, loptions)
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which compression settings should be set.
  `options` | Character string containing the name of the compression method and various parameters. The method set using the keyword, "METHOD=". Any remaining parameters are dependent on the compression method and are described below.

* **Returned value:**

  Returns the previous value set for compression behavior.

* **Description:**

  Compression is currently supported only on the HDF5 driver.

  Note that the responsibility for enabling compression falls only on the data producer.
  Any Silo clients attempting to read compressed data may do so without concern for whether the data in the file is compressed or not.
  If the data is compressed, decompression will occur automatically during read.
  This is true as long as the Silo library to which the client reading the data was compiled and linked has the necessary decompression code.
  Because writer and reader need not be compiled and linked to the same exact Silo library installation, each could be compiled with differing compression capabilities making it impossible to read data in some software configurations.

  To the extent possible, the public installations of Silo on LLNL systems have all been enabled with compatible compression features.
  However, because many application developers have taken to creating their own installations of Silo, it is important to consider the effect of disabling (or enabling) various compression features.

  Compression features are controlled by an arbitrary string, whose contents are described in more detail below.
  By default, the Silo library does not have compression enabled.
  A number of different compression techniques are available.

  Broadly speaking, compression methods available in Silo are either data agnostic or depend to some some extent on the kinds of data being processed.
  In addition, some compression methods are *lossy* and not suitable for some kinds of data (e.g. integer zonelist indexing data).

  Some compression settings are global to all compression methods.
  There are some global parameters that control behavior of compression algorithms.
  These must appear in the compression `options` string *before* any compression-specific parameters.

  The first is the error mode (`"ERRMODE=<word>"`) which controls how the Silo library responds when it encounters an error during compression and/or is unable to compress the data.
  The two options for `<word>` are `FALLBACK` or `FAIL`.
  Including `"ERRMODE=FALLBACK"` in the compression `options` string tells Silo that whenever compression fails, it should simply fallback to writing uncompressed data.
  Including `"ERRMODE=FAIL"` in the compression `options` string tells Silo to fail the write and return `E_COMPRESSION` error for the operation.
  Default behavior is `FALLBACK`.

  The second is the minimum size in bytes of a dataset to which compression should be applied.
  It is specified as `"MINSIZE=<int>"`.
  Any components of data objects below this size will not be compressed.

  The third is the minimum compression ratio to be achieved by compressing the data.
  It is specified as `"MINRATIO=<float>"`.
  For example, including `"MINRATIO=2.5"` in the compression `options` string tells Silo that all data must be compressed by at least a factor of 2.5:1.
  If it is unable the compress by at least this amount, Silo will either fallback or fail the write depending on the `ERRMODE` setting.
  `MINRATIO` is applicable only to the hzip compression method.

  **Compression Strategies**

  Finally, different compression approaches can be specified by separating them with a semi-colon `;` in the `options` argument.
  This allows Silo applications to build up something more like a compression *strategy*.
  For example, in the compression `options` string below (note the `;` separating the substrings)...

  ```
  DBSetCompression("ERRMODE=FALLBACK METHOD=ZFP RATE=4;ERRMODE=FALLBACK METHOD=GZIP LEVEL=6");
 
  ```

  Silo will first try applying ZFP compression with rate parameter of 4.
  If Silo decides it cannot apply that compression to a given dataset, it will try the next set of compression parameters in the `options` string.

  When building up a compression strategy string this way, it is best to build from compression methods which apply to more specific kinds of data *before* compression methods which work more agnostically.
  Silo will continue to try to apply the specified methods until it succeeds or runs out of options.
  Note, this does not mean Silo attempts to write the data multiple times, each time trying a different compression method.
  It means Silo takes what it knows about a given compression method and data it is trying to write and decides before the write if the specified compression can work.

  The remaining paragraphs describe compression algorithm specific options.

  GZIP compression
  : is enabled using `"METHOD=GZIP"` in the `options` string.

    GZIP recognizes the `LEVEL=<int>`, compression parameter.
    The compression level is an integer from 0 to 9, where 0 results in the fastest compression performance but at the expense of lower compression ratios.
    Likewise, a level of 9 results in the slowest compression performance but with possibly better compression ratios.
    If the `"LEVEL=<int>"` keyword does not appear in the `options` string or specifies invalid values, the default is level one (1).
    The GZIP method of compression is applied independently to float and integer data for all types of meshes and variables.
    It is also guaranteed to be available to all Silo clients.

    When GZIP compression is applied to floating point data, a secondary [HDF5 shuffle](https://docs.hdfgroup.org/hdf5/v1_14/group___d_c_p_l.html#ga31e09cb0bf2da2893eed8a72220e6521) filter is also applied to improve compressibilty of the data.

  SZIP compression:
  : is enabled using `"METHOD=SZIP"` in the `options` string.
    The SZIP compression algorithm is designed specifically for scientific data.
    SZIP recognizes the `BLOCK=<int>`, and `MASK={EC|NN}` parameters.
    The `BLOCK=<int>`, takes an *even* integer value from 2 to 32, with typical values being 8, 10, 16, or 32.

    This parameter affects the compression ratio; the more values vary, the smaller this number should be to achieve better performance.
    The `MASK=EC` setting, selects entropy coding method, this is best suited for data that has been processed, working best for small numbers.
    The `MASK=NN` setting, selects the nearest neighbor coding method, preprocesses the data then applies the EC method as above.
    The default parameters for SZIP compression are `"METHOD=SZIP BLOCK=4 MASK=NN"`.
    If in a subsequent write operation the value for `BLOCK` is bigger than the total number of elements in a dataset, the write will fail.
    This means that you should take care not to have compression turned on when doing small writes.
    To achieve optimal performance for SZIP compression, it is recommended that one select a value for `BLOCK` that is an integral divisor of the dataset's fastest-changing dimension.
    Note that the SZIP compression encoder *may* be licensed for non-commercial use only while the decoder (e.g. decompression) is unlimited.
    There is a newer, alternative implementation of SZIP available as libaec that has more flexible licensing.
    Note that SZIP decompression is **not** guaranteed to be available to all Silo clients; only those for which the Silo library was configured with SZIP compression capability enabled.
    Like GZIP, SZIP compression is applied to float and integer data independently of the types of meshes and variables.

  FPZIP compression
  : is enabled using `"METHOD=FPZIP"` in the `options` string.
    The FPZIP compression algorithm was developed by [Peter Lindstrom](https://github.com/lindstro) at LLNL and is also designed for high speed compression of regular arrays of data.
    FPZIP recognizes the `"LOSS=0|1|2|3"` parameter which specifies the amount of loss that is tolerable in the result in terms of quarters of full precision.
    For example, `"LOSS=3"` indicates that a loss of 3/4 of full precision is tolerable (resulting in 8 bit floats or 16 bit doubles).
    Note that for data being written from a double precision writer for down stream visualization purposes, visualization tools such as VisIt often enforce single precision data.
    Therefore, specifying a loss of 32 bits here for double precision data could have a dramatic impact on compression and I/O performance with negligible effect in down stream visualization.
    If the `LOSS` parameter is not specified, the default is `LOSS=0`.
    It is possible to build the Silo library without FPZIP compression support.
    So, it is not always guaranteed to exist.

  HZIP compression
  : is enabled using `"METHOD=HZIP"` in the `options` string.
    The HZIP compression algorithm was developed by [Peter Lindstrom](https://github.com/lindstro) at LLNL and is designed for high-speed compression of unstructured meshes of quad or hex elements and node-centered variables (it does not yet support zone-centered variables) defined on a mesh.
    Before applying this compression method to any given Silo mesh or variable object, the Silo library checks for compatibility with the constraints of the compression algorithm.
    If the mesh or variable object is compatible, the object will be written with compression enabled.
    Otherwise, compression will be silently ignored.
    It is possible to build the Silo library without HZIP compression support.
    So, it is not always guaranteed to exist.

    Note that FPZIP and HZIP compression features are **not** available in a BSD Licensed installation of Silo library.
    They are available only in a Legacy licensed installation of the Silo library.
    Also note that the FPZIP and HZIP compression libraries built into Silo here are unfortunately not name-mangled to avoid possible name collision with any versions of those libraries being independently used as standalone libraries.
    For applications using FPZIP and HZIP libraries independently of Silo, the Silo library will have to have been configured and installed **without** FPZIP and HZIP.
    Finally, note that the FPZIP and HZIP compression filters built into Silo here are named `"silo-fpzip"` and `"silo-hzip"` as far as HDF5 is concerned to avoid confusion with any versions of those filters possibly being independently used as standalone HDF5 plugins.

  ZFP compression
  : is enabled using `"METHOD=ZFP"` in the `options` string.
    ZFP compression in the Silo library uses a built-in version of the [H5Z-ZFP](https://h5z-zfp.readthedocs.io/en/latest/) compression filter.
    Data compressed with Silo using ZFP is fully compatible with any reader using the H5Z-ZFP compression filter.
    Use `"RATE=<float>"` to set compression mode to use ZFP's rate-based compression.
    Use `"ACCURACY=<float>"` to set compression mode to use ZFP's accuracy-based compression.
    Use `"PRECISION=<int>"` to set compression mode to use ZFP's precision-based compression.
    Use `"EXPERT=<minbits,maxbits,maxprec,minexp>"` to set compression mode to use ZFP's expert compression mode.
    Use `"REVERSIBLE"` to set compression mode to use ZFP's reversible compression.
    Note that all other ZFP related parameters having to do with data type and array dimensions are handled by Silo automatically during each
    `DBPutXxx()` call.

    The [H5Z-ZFP]() compression filter and ZFP library is built into Silo and uses the exact same source code in Silo as the standalone version.
    However, that filter's source code and ZFP library is name-mangled when built into Silo to avoid any collision with any versions of H5Z-ZFP and/or ZFP independently available as standalone shared libraries.

  HDF5 Plugin compression
  : is enabled using `"METHOD=HDF5_PLUGIN"` in the `options` string.
    Use `"ID=<filter-id>"` to set the specific HDF5 filter to be used.
    Use `"CDVALS=<uint0>,<uint1>,...,<uintK>"`, a comma-separated list of unsigned int values to specify filter parameters.
    Optionally, use `"PATH=<path-to-plugin-dir>"` to specify a path where the plugin shared library can be found.

    If the plugin allows *lossy* compression, include the keyword `"LOSSY"` in the compression string as in...

    ```
    DBSetCompression("METHOD=HDF5_PLUGIN LOSSY ID=32013 CDVALS=2,8")
    ```

    In the example above, the `HDF5_PLUGIN` approach is being applied for the ZFP (`ID=32013`) filter in *precision* mode (`cdvals[0]=2`) with a precision of `8`.
    Because ZFP compression is lossy in precision mode, we add `LOSSY` to the string.

    This last method allows Silo data producers to use any HDF5 compression filter plugin available but not necessarily built into the Silo library.
    However, because Silo has no builtin knowledge of whatever compression method is specified here, it can wind up applying the method in cases where it may not be appropriate.
    For example, if the method is lossy, Silo will know it is lossy only if the keyword `LOSSY` appears in the compression string.
    Alternatively, the caller can bound the use of such methods with calls to set and the reset compression params over code blocks where the caller knows the data being written is compatible with the compression being used..

{{ EndFunc }}

## `DBGetCompression()`
## `DBGetCompressionFile()`

* **Summary:** Get current compression parameters

* **C Signature:**

  ```
  char const *DBGetCompression()
  char const *DBGetCompressionFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgetcompress(options, loptions)
  ```

* **Arguments:**

  None

* **Returned value:**

  `NULL` if no compress parameters have been set.
  A string of compression parameters if compression has been set

* **Description:**

  Obtain the current compression parameters.
  Caller should **not** free the returned string.

{{ EndFunc }}

## `DBSetFriendlyHDF5Names()`
## `DBSetFriendlyHDF5NamesFile()`

* **Summary:** Set flag to indicate Silo should create friendly names for HDF5 datasets

* **C Signature:**

  ```
  int DBSetFriendlyHDF5Names(int enable)
  int DBSetFriendlyHDF5NamesFile(DBfile *dbfile, int enable)
  ```

* **Fortran Signature:**

  ```
  integer function dbsethdfnms(enable)
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which HDF5 friendly names property should be set
  `enable` | Flag to indicate if friendly names should be turned on (non-zero value) or off (zero).

* **Returned value:**

  Old setting for this flag

* **Description:**

  In versions of Silo prior to 4.8, the default behavior of the HDF5 driver was that it used HDF5 in a way that made the data somewhat UNnatural to the user when viewed with HDF5 tools such as [`h5ls`](https://docs.hdfgroup.org/hdf5/develop/_view_tools_view.html#subsecViewToolsViewContent_h5ls), [`h5dump`](https://docs.hdfgroup.org/hdf5/develop/_view_tools_view.html#subsecViewToolsViewContent_h5dump) and [`hdfview`](https://confluence.hdfgroup.org/display/HDFVIEW/HDFView+3.x+User%27s+Guide) as well as other tools that interact with the data via the HDF5 API.
  This was not a problem for Silo but was a problem for these and other HDF5 tools.

  `DBSetFriendlyHDF5Names()` was introduced as a way to address this issue so that the data in an HDF5 file written by Silo look more *natural* to HDF5.
  Calling `DBSetFriendlyHDF5Names()` with a value of one (`1`) will result in additional HDF5 metadata being added to the file (in the form of soft links) with better names (and locations) for Silo objects' datasets.
  Note that creation of links does increase the file size ever so slightly.
  This affect is less significant for larger files.
  It is also likely to have some negative but as yet to be investigated effect on I/O performance

  Calling `DBSetFriendlyHDF5Names()` with a value of two (`2`) will forgo the creation of soft links and instead write the actual dataset data where those links would have been created (e.g. the current working directory of the Silo file).
  This may be important for files consisting of a large number of objects as it eliminates the creation of the `/.silo` group and subsequent very large number of dataset objects in that one group.

  In versions of Silo 4.8 and newer, the default behavior of the Silo library is to use mode `2`, that is to create the datasets themselves there the links would have otherwise been created.

  If it was not obvious from the name, this method effects only the HDF5 driver.

{{ EndFunc }}

## `DBGetFriendlyHDF5Names()`
## `DBGetFriendlyHDF5NamesFile()`

* **Summary:** Get setting for friendly HDF5 names flag

* **C Signature:**

  ```
  int DBGetFriendlyHDF5Names()
  int DBGetFriendlyHDF5NamesFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgethdfnms()
  ```

* **Arguments:**

  `None`

* **Returned value:**

  The current setting for the HDF5 friendly names flag.

* **Description:**

  See [`DBSetFriendlyHDF5Names()`](#dbsetfriendlyhdf5names).


{{ EndFunc }}

## `DBSetDeprecateWarnings()`
## `DBSetDeprecateWarningsFile()`

* **Summary:** Set maximum number of deprecate warnings Silo will issue for any one function, option or convention

* **C Signature:**

  ```
  int DBSetDeprecateWarnings(int max_count)
  int DBSetDeprecateWarningsFile(DBfile *dbfile, int max_count)
  ```

* **Fortran Signature:**

  ```
  integer function dbsetdepwarn(max_count)
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which deprecation warning property should be set
  `max_count` | Maximum number of warnings Silo will issue for any single API function.

* **Returned value:**

  The old maximum number of deprecate warnings

* **Description:**

  Some of Silo's API functions have been deprecated.
  Some options on Silo objects have also been deprecated.
  Finally, some conventional arrays, such as `_visit_defvars`, have been deprecated.

  When an attempt to use a deprecated function, option or convention is detected, Silo will issue an error message on `stderr` and proceed normally.
  The default number of error messages any given deprecated function will report on `stderr` is 3.
  Note, this is on a per-deprecated function, option or convention basis.
  If this number is decreased to zero by calling `DBSetDeprecateWarnings(0)`, no warnings will be generated on `stderr`.
  If it is increased, more warnings will be issued.

  Note that deprecated functions, options and conventions are guaranteed to operate correctly only in the first release in which they become deprecated.
  In subsequent releases, they may be removed entirely.
  So, it is wise to run your application for a while without turning off deprecation warnings to get some inventory of functions that require attention.

{{ EndFunc }}

## `DBGetDeprecateWarnings()`
## `DBGetDeprecateWarningsFile()`

* **Summary:** Get maximum number of deprecated function warnings Silo will issue

* **C Signature:**

  ```
  int DBGetDeprecateWarnings()
  int DBGetDeprecateWarningsFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgetdepwarn()
  ```

* **Arguments:**

  `None`
* **Returned value:**

  The current maximum number of deprecate warnings

* **Description:**

{{ EndFunc }}

## `DBSetAllowLongStrComponents()`
## `DBSetAllowLongStrComponentsFile()`

* **Summary:** Allow for *long* string components of objects

* **C Signature:**

  ```
  int DBSetAllowLongStrComponents(int allow)
  int DBSetAllowLongStrComponentsFile(DBfile *dbfile, int allow)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | the file for which long string components should be allowed
  `allow` | the setting for the flag
  
* **Returned value:**

  The previous value of the setting

* **Description:**

  In earlier versions of Silo, string valued components of user-defined objects (e.g. written with [`DBWriteObject()`](generic.md#dbwriteobject) were limited in length to `1024` characters.
  This setting allows longer (arbitrary length) string components of user defined objects.

:::{warning}
Longer than normal component strings can result in creating objects in Silo files that are not readable by older versions (<4.10.3) of the Silo library.
:::

{{ EndFunc }}

## `DB_VERSION_GE()`

* **Summary:** Compile time macro to test silo version number

* **C Signature:**

  ```
  DB_VERSION_GE(Maj,Min,Pat)
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `Maj` | Major version number digit
  `Min` | Minor version number digit. A zero is equivalent to no minor digit.
  `Pat` | Patch version number digit. A zero is equivalent to no patch digit.

* **Returned value:**

  True (non-zero) if the combination of major, minor and patch digits results in a version number of the Silo library that is greater (e.g. newer) than or equal to the version of the Silo library being compiled against.
  False (zero), otherwise.

* **Description:**

  This macro is useful for writing version-specific code that interacts with the Silo library.
  Note, however, that this macro appeared in version 4.6.1 of the Silo library and is not available in earlier versions of the library.

  As an example of use, the function `DBSetDeprecateWarnings()` was introduced in Silo version 4.6 and not available in earlier versions.
  You could use this macro like so...

  ```C
  #if DB_VERSION_GE(4,6,0)

  DBSetDeprecateWarnings(0);

  #endif
  ```

{{ EndFunc }}

## `DBSetCompatibilityMode()`

* **Summary:** Set compatibility mode for subsequent object creations 

* **C Signature:**

  ```
  int DBSetCompatibilityMode(int mode)
  ```

* **Fortran Signature:**

  ```
  integer function dbsetcompat(mode)
  ```

* **Arguments:**

  Arg&nbsp;name | Description
  :---|:---
  `mode` | Mode to indicate how Silo library should behave for subsequent object creation operations. Pass either `DB_COMPAT_OVER_PERF` or `DB_PERF_OVER_COMPAT`. The default is `DB_COMPAT_OVER_PERF`. See description below for further details.

* **Returned value:**

  Previous setting for `mode`.

* **Description:**

  Silo's compatibility mode influences whether data can be exchanged between producers and consumers using dramatically different versions of Silo or an underlying I/O library such as HDF5 Silo depends on.

  By default, the Silo library operates to *maximize* compatibility of files created between newer and older versions of the library (or an underlying driver library such as HDF5).
  However, doing this may come at the cost of some lost performance.
  Better performance may be possible by using newer versions of Silo (or an underlying driver library such as HDF5) but the resulting data may not be readable by older versions of Silo (or older versions of an underlying driver library such as HDF5).

  Silo's compatibility mode is designed to enable producers and consumers to control the trade off between compatibility and performance.
  The compatibility mode can be set globally for the entire library with `DBSetCompatibilityMode()`.
  Alternatively, it can also be set for an individual Silo file when it is OR'd into the `mode` arg in the [`DBCreate`](files.md#dbcreate) or [`DBOpen`](files.md#dbopen) calls.
  When it is OR'd into the `mode` arg, that setting takes precedent over the global setting.
  There is no `DBSetCompatibilityModeFile()` because that requires having an already open file for which compatibility features would have had to have already been chosen.

  When `DB_COMPAT_OVER_PERF` is set (which is also the default), it means that when there is a choice in the way the Silo library behaves, compatibility will be prioritized over performance.
  In this mode, the Silo library endeavors to create data readable by the oldest version of Silo still likely in use (4.10) and/or the oldest version of the HDF5 library Silo is likely to be using (1.8).

  Compatibility applies to *entire* files.
  A file written with `DB_PERF_OVER_COMPAT` from a newer Silo and/or HDF5 library may be unreadable by an application using an older Silo and/or HDF5 library.

  :::{tip}
  There are likely circumstances where setting compatibility mode to prioritize performance over compatibility will result in better performance.
  It is difficult to quantify *better* and it will vary based on the particular use-cases.
  However, *better* might be anywhere between 2x and 10x for specific operations.
  :::

  When performance considerations need to take precedence, callers are free to set the compatibility mode to `DB_PERF_OVER_COMPAT` which favors performance over compatibility.
  However, all stakeholders should be made aware that the Silo file may not be readable by applications using older versions of Silo (or older versions of an underlying driver library such as HDF5).

  :::{danger}
  When `DB_PERF_OVER_COMPAT` is in effect (either for an individual file or for the whole library), files written may not be readable by all downstream consumers.
  This is more likely to be true if the data producer is using a newer version of Silo or HDF5 than a consumer and is less likely to be true if the data producer is using and older version of Silo or HDF5 than a consumer.
  In some cases, correcting downstream consumers may involve simply re-linking them with newer versions of Silo and/or HDF5.
  In other cases, correcting downstream consumers may require re-compiling them with newer versions of Silo and/or HDF5.
  :::

  As Silo has evolved, various new features have been introduced either to Silo itself or the underlying driver I/O library Silo uses which can impact the backward compatibility.

  An example of a Silo-level feature that impacted backward compatibility was the introduction of nameschemes for multi-block objects.
  Nameschemes were introduced in such a way that data producers using nameschemes produced files downstream consumers could no longer read correctly without modification.
  This is a bad outcome.
  This is especially true when an alternative would have been to have `DBGetMultiXxx()` methods (the methods that read multi-block objects) expand any nameschemes into the equivalent explicit lists of names thereby obeying the terms of the original, older `DBGetMultiXxx()` interface.
  Conceivably, this is something that is possible to handle if `DB_COMPAT_OVER_PERF` is OR'd with `DB_READ` in a [`DBOpen`](files.md#dbopen) call.
  Compatibility mode flags are not currently supported for `DB_READ` opens.

  Nameschemes represent a backward compatibility issue that is restricted to *some* objects (e.g. multi-block objects) in a Silo file.
  Other objects of the Silo file will remain readable by older versions of Silo (or older versions of the underlying driver library such as HDF5).
  An example of a Silo feature that can impact compatibility of the *whole file* is the choice of virtual file driver (VFD).
  In some cases, a data producer can select a virtual file driver (often driven by I/O performance considerations) which can be handled by a data consumer only if the consumer had been previously set up to handle it.
  Any workflow involving a Silo data consumer that was not set up to handle that virtual file driver would not be able to even open the file.

  The above examples underscore a commonly encountered compatibility trade off in persistent storage libraries like Silo.
  Compatibility (whether downstream consumers can read the data) is often pitted against performance.
  Best performance often requires data producers to utilize features of libraries that may break backward compatibility meaning downstream consumers using older versions of Silo (or older versions of the underlying driver library such as HDF5) may not be able to read the data without modification.

  These issues extend also to the underlying I/O driver libraries Silo uses such as HDF5.
  Data producers using newer versions of HDF5 underneath Silo and using newer features that offer better performance can produce HDF5 files that downstream consumers may not be able to read without modification.

  When compatibility is broken, in the most ideal cases a consumer may only need to be re-linked against a newer version of Silo and/or HDF5.
  This is the ideal case because it involves a minimum amount of work and can often be restricted to the consumer(s) needing it.
  In other cases, a consumer may need to be re-compiled and re-linked or worse, re-coded, re-compiled and re-linked.
  These latter cases are non-ideal because they often involve repercussions up and down the dependency chain.
  In these cases, no part of the workflow can be fixed until all parts of the workflow are fixed.

{{ EndFunc }}

## `DBGetCompatibilityMode()`
## `DBGetCompatibilityModeFile()`

* **Summary:** Get compatibility mode 

* **C Signature:**

  ```
  int DBGetCompatibilityMode()
  int DBGetCompatibilityModeFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  integer function dbgetcompat()
  ```

* **Arguments:**

  Arg&nbsp;name | Description
  :---|:---
  `dbfile` | The file for which compatibility mode settings for a specific file are desired.

* **Returned value:**

  The current compatibility mode of the library or file.

* **Description:**

  Because compatibility mode can be set differently for a file than for the library globally, two methods are provided to
  retrieve it's value.

{{ EndFunc }}

## `DBSetEvalNameschemes()`
## `DBSetEvalNameschemesFile()`

* **Summary:** Force library to evaluate nameschemes when getting multi-block objects

* **C Signature:**

  ```
  int DBSetEvalNameschemes(int eval)
  int DBSetEvalNameschemesFile(DBfile *dbfile, int eval)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg&nbsp;name | Description
  :---|:---
  `dbfile` | The file for which nameschemes should be evaluated during `DBGetMultixxx()` calls.
  `eval` | Flag to indicate desired namescheme evaluation state. A value of zero disables this feature. A value of non-zero enables it.

* **Returned value:**

  Previous setting for `eval`.

* **Description:**

  When the number of blocks in a multi-block object gets large (say > 10,000), it can wind up taking a lot of memory space and taking a long time to write and read.
  For example, a multi-block object with 50,000 blocks where each block has a file path consisting of 100 characters and a Silo object path of another 100 characters, the list of block names is 10 million characters or 10 mega bytes!
  Typically, however, all the block names are very similar and easily computable using an sprintf-style name generation scheme.

  [Nameschemes](subsets.md#dbmakenamescheme) were introduced as an optimization for this.
  In a `DBmultimesh` object, for example, that uses nameschemes, the `meshnames` member is `NULL`.
  A Silo data consumer that is not prepared for this can wind up `SEGV`'ing when attempting to reference block names.

  The `DBSetEvalNameschemes()` methods allow a consumer to force the Silo library to *evaluate* nameschemes whenever multi-block objects involving them are read.
  This means that when multi-block objects are read and they involve nameschemes, the Silo library will produce what would have been the contents of the list of block names member of the object and the `file_ns` and `block_ns` members will be `NULL`'d out. 
  This allows consumers to make a one-line change to their code and continue operating as they have before without having to deal with nameschemes.
  Alternatively, consumers can use [individual multi-block object conversion functions](utility.md#dbevalmultimeshnameschemes) directly themselves.

  :::{danger}
  The downside is that forcing the Silo library to evaluate nameschemes when reading multi-block objects involving nameschemes will be slower and will require potentially substantially more memory.
  So, this feature should be used with care.
  :::

  There is no question that introducing [nameschemes](subsets.md#dbmakenamescheme) to Silo created a backward compatibility issue which, in retrospect, could have been easily resolved by introducing this feature and having it on by default.

{{ EndFunc }}

## `DBGetEvalNameschemes()`
## `DBGetEvalNameschemesFile()`

* **Summary:** Get namescheme evaluation state

* **C Signature:**

  ```
  int DBGetEvalNameschemes()
  int DBGetEvalNameschemesFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg&nbsp;name | Description
  :---|:---
  `dbfile` | The file for which the namescheme evaluation state for a specific file is desired.

* **Returned value:**

  The current namescheme evaluation state of the library or file.

* **Description:**

{{ EndFunc }}

## `DBSetSmallArrayByteSize()`
## `DBSetSmallArrayByteSizeFile()`

* **Summary:** Set size threshold for arrays deemed too small for any *special* processing

* **C Signature:**

  ```
  int DBSetSmallArrayByteSize(int nbytes)
  int DBSetSmallArrayByteSizeFile(DBfile *dbfile, int nbytes)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg&nbsp;name | Description
  :---|:---
  `dbfile` | The file for which small array size threshold should be set.
  `nbytes` | Size in bytes of small array size threshold. Default is 2048 bytes. Maximum allowed is 65520 bytes.

* **Returned value:**

  Previous setting for `nbytes`.

* **Description:**

  This setting controls the size threshold for arrays deemed to small for any *special* processing.
  Special processing includes things like compression, checksumming, chunking, etc.
  On the PDB driver, this setting is ignored because the PDB driver offers very little special processing.
  On the HDF5 driver, this setting also controls whether the array is stored in HDF5 using [`COMPACT`](https://support.hdfgroup.org/documentation/hdf5/latest/_l_b_dset_layout.html#title4) storage.
  However, `COMPACT` storage in HDF5 has an upper bound of 65520 bytes.
  Setting the small array size threshold above this value will lead to eventual write errors.

{{ EndFunc }}

## `DBGetSmallArrayByteSize()`
## `DBGetSmallArrayByteSizeFile()`

* **Summary:** Get small array byte size threshold

* **C Signature:**

  ```
  int DBGetSmallArrayByteSize()
  int DBGetSmallArrayByteSizeFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg&nbsp;name | Description
  :---|:---
  `dbfile` | The file for which small array byte size threshold is desired.

* **Returned value:**

  The current small array byte size threshold of the library or file.

* **Description:**

{{ EndFunc }}

## `DBSetDisableMalformedChecks()`
## `DBSetDisableMalformedChecksFile()`

* **Summary:** Disable automatic checks for malformed file objects

* **C Signature:**

  ```
  int DBSetDisableMalformedChecks(int disable)
  int DBSetDisableMalformedChecksFile(DBfile *dbfile, int disable)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Arguments:**

  Arg name | Description
  :---|:---
  `dbfile` | The file for which the malformed checks property is desired.
  `disable` | A non-zero value disables automatic checks for malformed file objects. A zero value enables these checks. The default is zero.

* **Returned value:**

  Returns the previous setting of the value.

* **Description:**

  By default, Silo checks for malformed objects as it reads them from a file.
  This property controls whether those automatic checks are disabled for the library or a specific file.
  Disabling these checks can expose callers to memory errors and security vulnerabilities when reading malformed objects.
  This property does not control explicit calls to Silo's *validate* methods.

{{ EndFunc }}

## `DBGetDisableMalformedChecks()`
## `DBGetDisableMalformedChecksFile()`

* **Summary:** Get current setting for the disable malformed checks flag

* **C Signature:**

  ```
  int DBGetDisableMalformedChecks(void)
  int DBGetDisableMalformedChecksFile(DBfile *dbfile)
  ```

* **Fortran Signature:**

  ```
  None
  ```

* **Returned value:**

  Returns the current setting for the disable malformed checks flag of the library or the specified file.

* **Description:**

  See [`DBSetDisableMalformedChecks`](#dbsetdisablemalformedchecks) for a description of the meaning of this flag.

{{ EndFunc }}
