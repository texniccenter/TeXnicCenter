#~ Generates Dictionaries.vcxproj and Dictionaries.vcxproj.filters.
#~
#~ The project copies all dictionaries (*.aff, *.dic) found in the folder of this script
#~ to the "Dictionaries" folder next to the TeXnicCenter executable.
#~
#~ Run this script after adding or removing a dictionary:
#~   python genDictionariesProject.py

from pathlib import Path

#~ A dictionary consists of two files: the affix rules and the word list.
DICTEXTENSIONS = [".aff", ".dic"]

#~ The head defines the OutDir for all configurations and platforms.
#~ The ProjectGuid must not change, since TeXnicCenter.sln refers to it.
VCPROJHEAD = r"""<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup Label="ProjectConfigurations">
    <ProjectConfiguration Include="Debug|Win32">
      <Configuration>Debug</Configuration>
      <Platform>Win32</Platform>
    </ProjectConfiguration>
    <ProjectConfiguration Include="Debug|x64">
      <Configuration>Debug</Configuration>
      <Platform>x64</Platform>
    </ProjectConfiguration>
    <ProjectConfiguration Include="Release|Win32">
      <Configuration>Release</Configuration>
      <Platform>Win32</Platform>
    </ProjectConfiguration>
    <ProjectConfiguration Include="Release|x64">
      <Configuration>Release</Configuration>
      <Platform>x64</Platform>
    </ProjectConfiguration>
  </ItemGroup>
  <PropertyGroup Label="Globals">
    <ProjectGuid>{8BCF7B96-863C-43BE-9B8A-84B8AAB304C7}</ProjectGuid>
    <RootNamespace>Dictionaries</RootNamespace>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Release|Win32'" Label="Configuration">
    <ConfigurationType>Utility</ConfigurationType>
    <PlatformToolset>v145</PlatformToolset>
  </PropertyGroup>
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Debug|Win32'" Label="Configuration">
    <ConfigurationType>Utility</ConfigurationType>
    <PlatformToolset>v145</PlatformToolset>
  </PropertyGroup>
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'" Label="Configuration">
    <ConfigurationType>Utility</ConfigurationType>
    <CharacterSet>MultiByte</CharacterSet>
    <WholeProgramOptimization>true</WholeProgramOptimization>
    <PlatformToolset>v145</PlatformToolset>
  </PropertyGroup>
  <PropertyGroup Condition="'$(Configuration)|$(Platform)'=='Debug|x64'" Label="Configuration">
    <ConfigurationType>Utility</ConfigurationType>
    <CharacterSet>MultiByte</CharacterSet>
    <PlatformToolset>v145</PlatformToolset>
  </PropertyGroup>
  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.props" />
  <ImportGroup Label="ExtensionSettings">
  </ImportGroup>
  <ImportGroup Condition="'$(Configuration)|$(Platform)'=='Release|Win32'" Label="PropertySheets">
    <Import Project="$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
  <ImportGroup Condition="'$(Configuration)|$(Platform)'=='Debug|Win32'" Label="PropertySheets">
    <Import Project="$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
  <ImportGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'" Label="PropertySheets">
    <Import Project="$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
  <ImportGroup Condition="'$(Configuration)|$(Platform)'=='Debug|x64'" Label="PropertySheets">
    <Import Project="$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props" Condition="exists('$(UserRootDir)\Microsoft.Cpp.$(Platform).user.props')" Label="LocalAppDataPlatform" />
  </ImportGroup>
  <PropertyGroup Label="UserMacros" />
  <PropertyGroup>
    <_ProjectFileVersion>10.0.30319.1</_ProjectFileVersion>
    <OutDir Condition="'$(Configuration)|$(Platform)'=='Debug|Win32'">$(SolutionDir)\Output\Product\$(Platform)\$(Configuration)\Dictionaries\</OutDir>
    <IntDir Condition="'$(Configuration)|$(Platform)'=='Debug|Win32'">$(SolutionDir)\Output\Intermediate\$(Platform)\$(ProjectName)\$(Configuration)\</IntDir>
    <ExtensionsToDeleteOnClean Condition="'$(Configuration)|$(Platform)'=='Debug|Win32'">*.dic;*.aff</ExtensionsToDeleteOnClean>
    <OutDir Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">$(SolutionDir)\Output\Product\$(Platform)\$(Configuration)\Dictionaries\</OutDir>
    <IntDir Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">$(SolutionDir)\Output\Intermediate\$(Platform)\$(ProjectName)\$(Configuration)\</IntDir>
    <ExtensionsToDeleteOnClean Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">*.dic;*.aff</ExtensionsToDeleteOnClean>
    <OutDir Condition="'$(Configuration)|$(Platform)'=='Release|Win32'">$(SolutionDir)\Output\Product\$(Platform)\$(Configuration)\Dictionaries\</OutDir>
    <IntDir Condition="'$(Configuration)|$(Platform)'=='Release|Win32'">$(SolutionDir)\Output\Intermediate\$(Platform)\$(ProjectName)\$(Configuration)\</IntDir>
    <ExtensionsToDeleteOnClean Condition="'$(Configuration)|$(Platform)'=='Release|Win32'">*.dic;*.aff</ExtensionsToDeleteOnClean>
    <OutDir Condition="'$(Configuration)|$(Platform)'=='Release|x64'">$(SolutionDir)\Output\Product\$(Platform)\$(Configuration)\Dictionaries\</OutDir>
    <IntDir Condition="'$(Configuration)|$(Platform)'=='Release|x64'">$(SolutionDir)\Output\Intermediate\$(Platform)\$(ProjectName)\$(Configuration)\</IntDir>
    <ExtensionsToDeleteOnClean Condition="'$(Configuration)|$(Platform)'=='Release|x64'">*.dic;*.aff</ExtensionsToDeleteOnClean>
  </PropertyGroup>
  <ItemDefinitionGroup Condition="'$(Configuration)|$(Platform)'=='Debug|x64'">
    <Midl>
      <TargetEnvironment>X64</TargetEnvironment>
    </Midl>
  </ItemDefinitionGroup>
  <ItemDefinitionGroup Condition="'$(Configuration)|$(Platform)'=='Release|x64'">
    <Midl>
      <TargetEnvironment>X64</TargetEnvironment>
    </Midl>
  </ItemDefinitionGroup>
  <ItemGroup>
"""

VCPROJFOOT = r"""  </ItemGroup>
  <Import Project="$(VCTargetsPath)\Microsoft.Cpp.targets" />
  <ImportGroup Label="ExtensionTargets">
  </ImportGroup>
</Project>"""

#~ No conditions here: all configurations and platforms share the same build command.
DICTFILETEMPLATE = r"""    <CustomBuild Include="%s">
      <FileType>Document</FileType>
      <Message>Copying File...</Message>
      <Command>copy /y "%%(FullPath)" "$(OutDir)%%(Filename)%%(Extension)"</Command>
      <Outputs>$(OutDir)%%(Filename)%%(Extension)</Outputs>
    </CustomBuild>
"""


FILTERSHEAD = r"""<?xml version="1.0" encoding="utf-8"?>
<Project ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
  <ItemGroup>
"""

FILTERFILE = r"""    <CustomBuild Include="%s">
      <Filter>Dictionaries</Filter>
    </CustomBuild>
"""

FILTERSFOOT = r"""  </ItemGroup>
  <ItemGroup>
    <Filter Include="Dictionaries">
      <UniqueIdentifier>{5f4cbb65-6dd0-4f21-9762-1e878545195a}</UniqueIdentifier>
    </Filter>
  </ItemGroup>
</Project>"""


def FindDictionaryFiles(path):
    #~ Sorted, such that the generated files do not depend on the order in the file system.
    return sorted((f for f in path.iterdir() if f.is_file() and f.suffix.lower() in DICTEXTENSIONS),
                  key=lambda f: f.name.lower())


def WarnAboutIncompleteDictionaries(dictfiles):
    #~ The spell checker needs both files of a dictionary.
    names = {f.name.lower() for f in dictfiles}
    for f in dictfiles:
        for ext in DICTEXTENSIONS:
            if f.with_suffix(ext).name.lower() not in names:
                print("WARNING: %s has no matching %s file" % (f.name, ext))


def WriteProjectFile(path, content):
    #~ Same as Visual Studio: UTF-8 with BOM, CRLF, no newline at the end.
    with path.open(mode="w", encoding="utf-8-sig", newline="\r\n") as outfile:
        outfile.write(content)


if __name__ == "__main__":

    #~ Works from any current directory
    dictpath = Path(__file__).resolve().parent

    dictfiles = FindDictionaryFiles(dictpath)
    for f in dictfiles:
        print(f.name)
    WarnAboutIncompleteDictionaries(dictfiles)

    WriteProjectFile(dictpath / "Dictionaries.vcxproj",
                     VCPROJHEAD + "".join(DICTFILETEMPLATE % f.name for f in dictfiles) + VCPROJFOOT)
    WriteProjectFile(dictpath / "Dictionaries.vcxproj.filters",
                     FILTERSHEAD + "".join(FILTERFILE % f.name for f in dictfiles) + FILTERSFOOT)

    print("%d files written to Dictionaries.vcxproj" % len(dictfiles))
