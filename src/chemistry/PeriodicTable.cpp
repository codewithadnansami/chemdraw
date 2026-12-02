#include "PeriodicTable.h"

namespace MolForge {

const PeriodicTable& PeriodicTable::instance() {
    static PeriodicTable pt;
    return pt;
}

PeriodicTable::PeriodicTable() {
    init();
}

void PeriodicTable::init() {
    auto add = [this](int num, const QString &sym, const QString &name, double mass, double exact,
                      double rad, const QColor &color, int val, int grp, int per) {
        ElementInfo info{num, sym, name, mass, exact, rad, color, val, grp, per};
        m_byNumber[num] = info;
        m_bySymbol[sym.toUpper()] = num;
        m_list.append(info);
    };

    // Row 1
    add(1, "H", "Hydrogen", 1.008, 1.007825, 0.31, QColor(0xFF, 0xFF, 0xFF), 1, 1, 1);
    add(2, "He", "Helium", 4.0026, 4.002602, 0.28, QColor(0xD9, 0xFF, 0xFF), 0, 18, 1);

    // Row 2
    add(3, "Li", "Lithium", 6.94, 7.016004, 1.28, QColor(0xCC, 0x80, 0xFF), 1, 1, 2);
    add(4, "Be", "Beryllium", 9.0122, 9.012182, 0.96, QColor(0xC2, 0xFF, 0x00), 2, 2, 2);
    add(5, "B", "Boron", 10.81, 11.009305, 0.84, QColor(0xFF, 0xB5, 0xB5), 3, 13, 2);
    add(6, "C", "Carbon", 12.011, 12.000000, 0.76, QColor(0x33, 0x33, 0x33), 4, 14, 2);
    add(7, "N", "Nitrogen", 14.007, 14.003074, 0.71, QColor(0x30, 0x50, 0xF8), 3, 15, 2);
    add(8, "O", "Oxygen", 15.999, 15.994915, 0.66, QColor(0xFF, 0x0D, 0x0D), 2, 16, 2);
    add(9, "F", "Fluorine", 18.9984, 18.998403, 0.57, QColor(0x90, 0xE0, 0x50), 1, 17, 2);
    add(10, "Ne", "Neon", 20.1797, 19.992440, 0.58, QColor(0xB3, 0xE3, 0xF5), 0, 18, 2);

    // Row 3
    add(11, "Na", "Sodium", 22.9898, 22.989769, 1.66, QColor(0xAB, 0x5C, 0xF2), 1, 1, 3);
    add(12, "Mg", "Magnesium", 24.305, 23.985042, 1.41, QColor(0x8A, 0xF0, 0x47), 2, 2, 3);
    add(13, "Al", "Aluminum", 26.9815, 26.981538, 1.21, QColor(0xBF, 0xA6, 0xA6), 3, 13, 3);
    add(14, "Si", "Silicon", 28.085, 27.976927, 1.11, QColor(0xF0, 0xC8, 0xA0), 4, 14, 3);
    add(15, "P", "Phosphorus", 30.9738, 30.973762, 1.07, QColor(0xFF, 0x80, 0x00), 3, 15, 3);
    add(16, "S", "Sulfur", 32.06, 31.972071, 1.05, QColor(0xFF, 0xFF, 0x30), 2, 16, 3);
    add(17, "Cl", "Chlorine", 35.45, 34.968853, 1.02, QColor(0x1F, 0xF0, 0x1F), 1, 17, 3);
    add(18, "Ar", "Argon", 39.948, 39.962383, 1.06, QColor(0x80, 0xD1, 0xE3), 0, 18, 3);

    // Row 4
    add(19, "K", "Potassium", 39.0983, 38.963707, 2.03, QColor(0x8F, 0x40, 0xD4), 1, 1, 4);
    add(20, "Ca", "Calcium", 40.078, 39.962591, 1.76, QColor(0x3D, 0xFF, 0x00), 2, 2, 4);
    add(21, "Sc", "Scandium", 44.9559, 44.955910, 1.70, QColor(0xE6, 0xE6, 0xE6), 3, 3, 4);
    add(22, "Ti", "Titanium", 47.867, 47.947947, 1.60, QColor(0xBF, 0xC2, 0xC7), 4, 4, 4);
    add(23, "V", "Vanadium", 50.9415, 50.943960, 1.53, QColor(0xA6, 0xA6, 0xAB), 5, 5, 4);
    add(24, "Cr", "Chromium", 51.9961, 51.940507, 1.39, QColor(0x8A, 0x99, 0xC7), 6, 6, 4);
    add(25, "Mn", "Manganese", 54.938, 54.938044, 1.39, QColor(0x9C, 0x7A, 0xC7), 2, 7, 4);
    add(26, "Fe", "Iron", 55.845, 55.934937, 1.32, QColor(0xE0, 0x66, 0x33), 2, 8, 4);
    add(27, "Co", "Cobalt", 58.9332, 58.933194, 1.26, QColor(0xF0, 0x90, 0xA0), 2, 9, 4);
    add(28, "Ni", "Nickel", 58.6934, 57.935343, 1.24, QColor(0x50, 0xD0, 0x50), 2, 10, 4);
    add(29, "Cu", "Copper", 63.546, 62.929598, 1.32, QColor(0xC8, 0x80, 0x33), 2, 11, 4);
    add(30, "Zn", "Zinc", 65.38, 63.929142, 1.22, QColor(0x7D, 0x80, 0xB0), 2, 12, 4);
    add(31, "Ga", "Gallium", 69.723, 68.925574, 1.22, QColor(0xC2, 0x8F, 0x8F), 3, 13, 4);
    add(32, "Ge", "Germanium", 72.63, 73.921178, 1.20, QColor(0x66, 0x8F, 0x8F), 4, 14, 4);
    add(33, "As", "Arsenic", 74.9216, 74.921595, 1.19, QColor(0xBD, 0x80, 0xE3), 3, 15, 4);
    add(34, "Se", "Selenium", 78.971, 79.916521, 1.20, QColor(0xFF, 0xA1, 0x00), 2, 16, 4);
    add(35, "Br", "Bromine", 79.904, 78.918337, 1.20, QColor(0xA6, 0x29, 0x29), 1, 17, 4);
    add(36, "Kr", "Krypton", 83.798, 83.911507, 1.16, QColor(0x5C, 0xB8, 0xD1), 0, 18, 4);

    // Row 5
    add(37, "Rb", "Rubidium", 85.4678, 84.911789, 2.16, QColor(0x70, 0x2E, 0xB0), 1, 1, 5);
    add(38, "Sr", "Strontium", 87.62, 87.905612, 1.91, QColor(0x00, 0xFF, 0x00), 2, 2, 5);
    add(39, "Y", "Yttrium", 88.9058, 88.905848, 1.62, QColor(0x94, 0xFF, 0xFF), 3, 3, 5);
    add(40, "Zr", "Zirconium", 91.224, 89.904704, 1.45, QColor(0x94, 0xE0, 0xE0), 4, 4, 5);
    add(41, "Nb", "Niobium", 92.9064, 92.906378, 1.34, QColor(0x73, 0xC2, 0xC9), 5, 5, 5);
    add(42, "Mo", "Molybdenum", 95.95, 97.905408, 1.30, QColor(0x54, 0xB5, 0xB5), 6, 6, 5);
    add(43, "Tc", "Technetium", 98.0, 97.907216, 1.27, QColor(0x3B, 0x9E, 0x9E), 7, 7, 5);
    add(44, "Ru", "Ruthenium", 101.07, 101.904350, 1.25, QColor(0x24, 0x8F, 0x8F), 8, 8, 5);
    add(45, "Rh", "Rhodium", 102.9055, 102.905504, 1.25, QColor(0x0A, 0x7D, 0x8C), 9, 9, 5);
    add(46, "Pd", "Palladium", 106.42, 105.903486, 1.28, QColor(0x00, 0x69, 0x85), 10, 10, 5);
    add(47, "Ag", "Silver", 107.8682, 106.905093, 1.45, QColor(0xC0, 0xC0, 0xC0), 1, 11, 5);
    add(48, "Cd", "Cadmium", 112.414, 113.903358, 1.48, QColor(0xFF, 0xD9, 0x8F), 2, 12, 5);
    add(49, "In", "Indium", 114.818, 114.903878, 1.44, QColor(0xA6, 0x75, 0x73), 3, 13, 5);
    add(50, "Sn", "Tin", 118.71, 119.902197, 1.39, QColor(0x66, 0x80, 0x80), 4, 14, 5);
    add(51, "Sb", "Antimony", 121.76, 120.903815, 1.39, QColor(0x9E, 0x63, 0xB5), 5, 15, 5);
    add(52, "Te", "Tellurium", 127.6, 129.906224, 1.37, QColor(0xD4, 0x7A, 0x00), 2, 16, 5);
    add(53, "I", "Iodine", 126.9045, 126.904473, 1.39, QColor(0x94, 0x00, 0x94), 1, 17, 5);
    add(54, "Xe", "Xenon", 131.293, 131.904153, 1.31, QColor(0x42, 0x9E, 0xB0), 0, 18, 5);

    // Row 6
    add(55, "Cs", "Cesium", 132.9055, 132.905452, 2.35, QColor(0x57, 0x17, 0x8F), 1, 1, 6);
    add(56, "Ba", "Barium", 137.327, 137.905247, 1.98, QColor(0x00, 0xC9, 0x00), 2, 2, 6);
    add(57, "La", "Lanthanum", 138.9055, 138.906353, 1.69, QColor(0x70, 0xD4, 0xFF), 3, 3, 6);
    add(58, "Ce", "Cerium", 140.116, 139.905434, 1.65, QColor(0xFF, 0xFF, 0xC7), 3, 4, 6);
    add(59, "Pr", "Praseodymium", 140.9077, 140.907652, 1.65, QColor(0xD9, 0xFF, 0xC7), 3, 5, 6);
    add(60, "Nd", "Neodymium", 144.242, 141.907723, 1.64, QColor(0xC7, 0xFF, 0xC7), 3, 6, 6);
    add(61, "Pm", "Promethium", 145.0, 144.912749, 1.63, QColor(0xA3, 0xFF, 0xC7), 3, 7, 6);
    add(62, "Sm", "Samarium", 150.36, 151.919732, 1.62, QColor(0x8F, 0xFF, 0xC7), 3, 8, 6);
    add(63, "Eu", "Europium", 151.964, 152.921230, 1.85, QColor(0x61, 0xFF, 0xC7), 3, 9, 6);
    add(64, "Gd", "Gadolinium", 157.25, 157.924104, 1.61, QColor(0x45, 0xFF, 0xC7), 3, 10, 6);
    add(65, "Tb", "Terbium", 158.9254, 158.925347, 1.59, QColor(0x30, 0xFF, 0xC7), 3, 11, 6);
    add(66, "Dy", "Dysprosium", 162.50, 163.929175, 1.59, QColor(0x1F, 0xFF, 0xC7), 3, 12, 6);
    add(67, "Ho", "Holmium", 164.9303, 164.930322, 1.58, QColor(0x00, 0xFF, 0x9C), 3, 13, 6);
    add(68, "Er", "Erbium", 167.259, 165.930293, 1.57, QColor(0x00, 0xE6, 0x75), 3, 14, 6);
    add(69, "Tm", "Thulium", 168.9342, 168.934211, 1.56, QColor(0x00, 0xD4, 0x52), 3, 15, 6);
    add(70, "Yb", "Ytterbium", 173.054, 173.938862, 1.74, QColor(0x00, 0xBF, 0x38), 3, 16, 6);
    add(71, "Lu", "Lutetium", 174.9668, 174.940772, 1.56, QColor(0x00, 0xAB, 0x24), 3, 17, 6);
    add(72, "Hf", "Hafnium", 178.49, 179.946550, 1.44, QColor(0x4D, 0xC2, 0xC9), 4, 4, 6);
    add(73, "Ta", "Tantalum", 180.9479, 180.947996, 1.34, QColor(0x4D, 0xA6, 0xB5), 5, 5, 6);
    add(74, "W", "Tungsten", 183.84, 183.950931, 1.30, QColor(0x21, 0x94, 0xD6), 6, 6, 6);
    add(75, "Re", "Rhenium", 186.207, 186.955753, 1.28, QColor(0x26, 0x7D, 0xAB), 7, 7, 6);
    add(76, "Os", "Osmium", 190.23, 191.961481, 1.26, QColor(0x26, 0x66, 0x96), 8, 8, 6);
    add(77, "Ir", "Iridium", 192.217, 192.962926, 1.27, QColor(0x17, 0x54, 0x87), 9, 9, 6);
    add(78, "Pt", "Platinum", 195.084, 194.964791, 1.36, QColor(0xD0, 0xD0, 0xE0), 10, 10, 6);
    add(79, "Au", "Gold", 196.9666, 196.966569, 1.36, QColor(0xFF, 0xD1, 0x23), 11, 11, 6);
    add(80, "Hg", "Mercury", 200.592, 201.970643, 1.32, QColor(0xB8, 0xB8, 0xD0), 12, 12, 6);
    add(81, "Tl", "Thallium", 204.38, 204.974428, 1.45, QColor(0xA6, 0x54, 0x4D), 3, 13, 6);
    add(82, "Pb", "Lead", 207.2, 207.976652, 1.46, QColor(0x57, 0x59, 0x61), 4, 14, 6);
    add(83, "Bi", "Bismuth", 208.9804, 208.980399, 1.48, QColor(0x9E, 0x4F, 0xB5), 5, 15, 6);
    add(84, "Po", "Polonium", 209.0, 208.982430, 1.40, QColor(0xAB, 0x5C, 0x00), 2, 16, 6);
    add(85, "At", "Astatine", 210.0, 209.987148, 1.50, QColor(0x75, 0x4F, 0x45), 1, 17, 6);
    add(86, "Rn", "Radon", 222.0, 222.017578, 1.45, QColor(0x42, 0x82, 0x96), 0, 18, 6);

    // Row 7
    add(87, "Fr", "Francium", 223.0, 223.019736, 2.60, QColor(0x42, 0x00, 0x66), 1, 1, 7);
    add(88, "Ra", "Radium", 226.0, 226.025410, 2.21, QColor(0x00, 0x7D, 0x00), 2, 2, 7);
    add(89, "Ac", "Actinium", 227.0, 227.027747, 1.80, QColor(0x70, 0xAB, 0xFA), 3, 3, 7);
    add(90, "Th", "Thorium", 232.0377, 232.038055, 1.65, QColor(0x00, 0xBA, 0xFF), 4, 4, 7);
    add(91, "Pa", "Protactinium", 231.0359, 231.035884, 1.56, QColor(0x00, 0xA1, 0xFF), 5, 5, 7);
    add(92, "U", "Uranium", 238.0289, 238.050788, 1.56, QColor(0x00, 0x8F, 0xFF), 6, 6, 7);
    add(93, "Np", "Neptunium", 237.0, 237.048173, 1.56, QColor(0x00, 0x80, 0xFF), 5, 7, 7);
    add(94, "Pu", "Plutonium", 244.0, 244.064204, 1.56, QColor(0x00, 0x6B, 0xFF), 4, 8, 7);
    add(95, "Am", "Americium", 243.0, 243.061381, 1.73, QColor(0x54, 0x5C, 0xF2), 3, 9, 7);
    add(96, "Cm", "Curium", 247.0, 247.070354, 1.69, QColor(0x78, 0x54, 0xE3), 3, 10, 7);
    add(97, "Bk", "Berkelium", 247.0, 247.070307, 1.54, QColor(0x8A, 0x4F, 0xE3), 3, 11, 7);
    add(98, "Cf", "Californium", 251.0, 251.079587, 1.83, QColor(0xA1, 0x36, 0xD4), 3, 12, 7);
    add(99, "Es", "Einsteinium", 252.0, 252.082980, 1.50, QColor(0xB3, 0x1F, 0xBA), 3, 13, 7);
    add(100, "Fm", "Fermium", 257.0, 257.095105, 1.50, QColor(0xB3, 0x1F, 0xA3), 3, 14, 7);
    add(101, "Md", "Mendelevium", 258.0, 258.098431, 1.50, QColor(0xB3, 0x0A, 0x8F), 3, 15, 7);
    add(102, "No", "Nobelium", 259.0, 259.101036, 1.50, QColor(0xBD, 0x0D, 0x87), 2, 16, 7);
    add(103, "Lr", "Lawrencium", 266.0, 266.119830, 1.50, QColor(0xC7, 0x00, 0x66), 3, 17, 7);
    add(104, "Rf", "Rutherfordium", 267.0, 267.121790, 1.57, QColor(0xCC, 0x00, 0x59), 4, 4, 7);
    add(105, "Db", "Dubnium", 268.0, 268.125670, 1.49, QColor(0xD1, 0x00, 0x4F), 5, 5, 7);
    add(106, "Sg", "Seaborgium", 269.0, 269.128500, 1.43, QColor(0xD9, 0x00, 0x45), 6, 6, 7);
    add(107, "Bh", "Bohrium", 270.0, 270.133360, 1.41, QColor(0xE0, 0x00, 0x38), 7, 7, 7);
    add(108, "Hs", "Hassium", 270.0, 269.133700, 1.34, QColor(0xE6, 0x00, 0x2E), 8, 8, 7);
    add(109, "Mt", "Meitnerium", 278.0, 278.156310, 1.29, QColor(0xEB, 0x00, 0x26), 9, 9, 7);
    add(110, "Ds", "Darmstadtium", 281.0, 281.164510, 1.28, QColor(0xF0, 0x00, 0x1F), 10, 10, 7);
    add(111, "Rg", "Roentgenium", 282.0, 282.169120, 1.21, QColor(0xF5, 0x00, 0x17), 11, 11, 7);
    add(112, "Cn", "Copernicium", 285.0, 285.177120, 1.22, QColor(0xFA, 0x00, 0x0F), 12, 12, 7);
    add(113, "Nh", "Nihonium", 286.0, 286.182210, 1.36, QColor(0xFF, 0x00, 0x08), 3, 13, 7);
    add(114, "Fl", "Flerovium", 289.0, 289.190420, 1.43, QColor(0xFF, 0x00, 0x00), 4, 14, 7);
    add(115, "Mc", "Moscovium", 290.0, 290.196000, 1.62, QColor(0xFF, 0x00, 0x00), 5, 15, 7);
    add(116, "Lv", "Livermorium", 293.0, 293.204490, 1.75, QColor(0xFF, 0x00, 0x00), 2, 16, 7);
    add(117, "Ts", "Tennessine", 294.0, 294.210460, 1.65, QColor(0xFF, 0x00, 0x00), 1, 17, 7);
    add(118, "Og", "Oganesson", 294.0, 294.213980, 1.57, QColor(0xFF, 0x00, 0x00), 0, 18, 7);
}

const ElementInfo* PeriodicTable::get(int atomicNumber) const {
    auto it = m_byNumber.find(atomicNumber);
    return (it != m_byNumber.end()) ? &it.value() : nullptr;
}

const ElementInfo* PeriodicTable::get(const QString &symbol) const {
    int num = m_bySymbol.value(symbol.toUpper(), 0);
    return get(num);
}

QList<ElementInfo> PeriodicTable::allElements() const {
    return m_list;
}

bool PeriodicTable::isValidElement(const QString &symbol) const {
    return m_bySymbol.contains(symbol.toUpper());
}

QColor PeriodicTable::elementColor(const QString &symbol) const {
    const ElementInfo *info = get(symbol);
    return info ? info->cpkColor : QColor(0x40, 0x40, 0x40);
}

} // namespace MolForge
