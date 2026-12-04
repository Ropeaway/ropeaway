// SPDX-License-Identifier: GPL-3.0-or-later
// Monomyth's EXP curves (pd_monomyth_exp.c): the EXP each level 0..100 starts at for [species], or NULL where its
// growth rate isn't known.
#ifndef PD_MONOMYTH_EXP_H
#define PD_MONOMYTH_EXP_H
const unsigned int* pd_monomyth_exp_row(int species);
#endif
