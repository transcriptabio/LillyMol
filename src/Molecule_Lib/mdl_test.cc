// Tests for MDL_File_Supporting_Material's name-in-M-tag option.

#include <fstream>
#include <string>

#include "gmock/gmock.h"
#include "gtest/gtest.h"

#include "Foundational/data_source/iwstring_data_source.h"

#include "mdl.h"
#include "molecule.h"
#include "moleculeio.h"

namespace {

// The stored form is the tag surrounded by single blanks, so that readmdl.h
// can match it as a whole word with contains().
constexpr char kPaddedReg[] = " REG ";

// Title of the fixture records below. Every test here is about whether an
// M record replaces it.
constexpr char kTitle[] = "the-title";

// Writes a one-atom V2000 record carrying `m_record` before M  END.
std::string
WriteSdfFixture(const char* stem, const char* m_record) {
  const std::string fname = testing::TempDir() + stem;
  std::ofstream output(fname);
  EXPECT_TRUE(output.good());
  output << kTitle << "\n  LillyMol\n\n"
         << "  1  0  0  0  0  0            999 V2000\n"
         << "    0.0000    0.0000    0.0000 C   0  0  0\n";
  if (m_record[0] != '\0') {
    output << m_record << '\n';
  }
  output << "M  END\n$$$$\n";
  return fname;
}

// Reads the single record in `fname`, configuring the reader with `options`.
Molecule
ReadOne(const std::string& fname, Molecule_Read_Options& options) {
  iwstring_data_source input(fname.c_str());
  EXPECT_TRUE(input.good());

  Molecule m;
  EXPECT_TRUE(m.read_molecule_ds(input, FILE_TYPE_SDF, options));
  return m;
}

// An unset option must stay empty. Padding it would store two blanks, which
// is not empty, and the branch in readmdl.h that consumes this is gated on
// length() and on the record containing the value -- so a padded empty tag
// matches every 'M  TAG payload' record and overwrites the molecule name.
TEST(NameInMTag, UnsetTagIsEmpty) {
  MDL_File_Supporting_Material mdlfos;
  EXPECT_TRUE(mdlfos.name_in_m_tag().empty());
}

TEST(NameInMTag, EmptyArgumentLeavesTagEmpty) {
  MDL_File_Supporting_Material mdlfos;
  mdlfos.set_mdl_name_in_m_tag(const_IWSubstring(""));
  EXPECT_TRUE(mdlfos.name_in_m_tag().empty());
}

TEST(NameInMTag, BlankArgumentLeavesTagEmpty) {
  MDL_File_Supporting_Material mdlfos;
  mdlfos.set_mdl_name_in_m_tag(const_IWSubstring("  "));
  EXPECT_TRUE(mdlfos.name_in_m_tag().empty());
}

TEST(NameInMTag, TagIsStoredPaddedWithSingleBlanks) {
  MDL_File_Supporting_Material mdlfos;
  mdlfos.set_mdl_name_in_m_tag(const_IWSubstring("REG"));
  EXPECT_EQ(mdlfos.name_in_m_tag(), kPaddedReg);
}

// rwmolecule.cc seeds each per-file object from the global one by passing the
// stored value back in, so the setter has to be a no-op on its own output.
// Without that, "REG" became "  REG  " per file and only matched records with
// two blanks around the tag.
TEST(NameInMTag, SetterIsIdempotent) {
  MDL_File_Supporting_Material mdlfos;
  mdlfos.set_mdl_name_in_m_tag(const_IWSubstring("REG"));
  mdlfos.set_mdl_name_in_m_tag(mdlfos.name_in_m_tag());
  EXPECT_EQ(mdlfos.name_in_m_tag(), kPaddedReg);
}

// With the option off, no M record may replace the name -- including a tag
// nobody has seen before. More than two words and a double blank are what
// used to trigger it.
TEST(NameInMTag, UnrecognisedMRecordDoesNotReplaceTheName) {
  const std::string fname =
      WriteSdfFixture("/mdl_unrecognised.sdf", "M  ZZZ  7 FABRICATED 9");

  Molecule_Read_Options options;
  options.mdl_file_supporting_material().set_ignore_unrecognised_mdl_m_records(1);

  EXPECT_EQ(ReadOne(fname, options).name(), kTitle);
}

TEST(NameInMTag, ShortUnrecognisedMRecordDoesNotReplaceTheName) {
  const std::string fname = WriteSdfFixture("/mdl_short.sdf", "M  ZZZ x");

  Molecule_Read_Options options;
  options.mdl_file_supporting_material().set_ignore_unrecognised_mdl_m_records(1);

  EXPECT_EQ(ReadOne(fname, options).name(), kTitle);
}

// And the option still does its job when it is asked for. A single blank
// either side of the tag in the record is the ordinary spelling.
TEST(NameInMTag, RequestedTagSuppliesTheName) {
  const std::string fname = WriteSdfFixture("/mdl_reg.sdf", "M  REG 98765");

  Molecule_Read_Options options;
  options.mdl_file_supporting_material().set_ignore_unrecognised_mdl_m_records(1);
  options.mdl_file_supporting_material().set_mdl_name_in_m_tag(
      const_IWSubstring("REG"));

  EXPECT_EQ(ReadOne(fname, options).name(), "98765");
}

TEST(NameInMTag, RequestedTagIgnoresOtherMRecords) {
  const std::string fname =
      WriteSdfFixture("/mdl_reg_other.sdf", "M  ZZZ  7 FABRICATED 9");

  Molecule_Read_Options options;
  options.mdl_file_supporting_material().set_ignore_unrecognised_mdl_m_records(1);
  options.mdl_file_supporting_material().set_mdl_name_in_m_tag(
      const_IWSubstring("REG"));

  EXPECT_EQ(ReadOne(fname, options).name(), kTitle);
}

}  // namespace
