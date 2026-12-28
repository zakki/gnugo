/* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * *\
 * This is GNU Go, a Go program. Contact gnugo@gnu.org, or see       *
 * http://www.gnu.org/software/gnugo/ for more information.          *
 *                                                                   *
 * Copyright 1999, 2000, 2001, 2002, 2003, 2004, 2005, 2006, 2007,   *
 * 2008, 2009, 2010 and 2011 by the Free Software Foundation.        *
 *                                                                   *
 * This program is free software; you can redistribute it and/or     *
 * modify it under the terms of the GNU General Public License as    *
 * published by the Free Software Foundation - version 3 or          *
 * (at your option) any later version.                               *
 *                                                                   *
 * This program is distributed in the hope that it will be useful,   *
 * but WITHOUT ANY WARRANTY; without even the implied warranty of    *
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the     *
 * GNU General Public License in file COPYING for more details.      *
 *                                                                   *
 * You should have received a copy of the GNU General Public         *
 * License along with this program; if not, write to the Free        *
 * Software Foundation, Inc., 51 Franklin Street, Fifth Floor,       *
 * Boston, MA 02111, USA.                                            *
\* * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * * */

#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "liberty.h"
#include "patterns.h"
#include "dfa-mkpat.h"

/* Regression test: copy_dfa() used to check
 *   p_to->max_states < p_from->last_state
 * instead of <=, causing a 1-element heap-buffer-overflow when copying
 * (p_from->last_state + 1) states into a DFA with max_states == last_state.
 */
static void
test_copy_dfa_exact_max_states(void)
{
  dfa_t dfa;
  dfa_t copy;
  char pat[DFA_INIT_SIZE];
  int i;
  int state;

  dfa_init();
  new_dfa(&dfa, "exact_states");
  new_dfa(&copy, "exact_states_copy");

  /* Pattern of length DFA_INIT_SIZE - 1 produces states 1..DFA_INIT_SIZE,
   * so last_state == DFA_INIT_SIZE == copy.max_states.
   */
  memset(pat, 'X', DFA_INIT_SIZE - 1);
  pat[DFA_INIT_SIZE - 1] = '\0';

  for (i = 0; i < 8; i++)
    dfa_add_string(&dfa, pat, 1, 0);

  dfa_finalize(&dfa);
  assert(dfa.last_state == DFA_INIT_SIZE);
  assert(dfa.max_states > dfa.last_state);

  copy_dfa(&copy, &dfa);
  assert(copy.last_state == DFA_INIT_SIZE);
  assert(copy.max_states > copy.last_state);

  /* Verify the transition chain and terminal attribute were copied intact. */
  state = 1;
  for (i = 0; i < DFA_INIT_SIZE - 1; i++) {
    state = copy.states[state].next[2];
    assert(state > 0 && state <= copy.last_state);
  }
  assert(copy.states[state].att > 0);
  assert(copy.indexes[copy.states[state].att].val == 1);

  kill_dfa(&copy);
  kill_dfa(&dfa);
  dfa_end();
}

/* Regression test: copy_dfa() had the same off-by-one bug for indexes
 * when p_to->max_indexes == p_from->last_index.
 */
static void
test_copy_dfa_exact_max_indexes(void)
{
  dfa_t dfa;
  dfa_t copy;
  int i;
  int count;
  int att;
  int state;

  dfa_init();
  new_dfa(&dfa, "exact_indexes");
  new_dfa(&copy, "exact_indexes_copy");

  /* Adding DFA_INIT_SIZE distinct attribute values on the same pattern
   * produces last_state == 2 and last_index == DFA_INIT_SIZE.
   */
  for (i = 1; i <= DFA_INIT_SIZE; i++)
    dfa_add_string(&dfa, "X", i, 0);

  dfa_finalize(&dfa);
  assert(dfa.last_state < DFA_INIT_SIZE);
  assert(dfa.last_index == DFA_INIT_SIZE);
  assert(dfa.max_indexes > dfa.last_index);

  copy_dfa(&copy, &dfa);
  assert(copy.last_index == DFA_INIT_SIZE);
  assert(copy.max_indexes > copy.last_index);

  /* Verify all DFA_INIT_SIZE attributes are present on the terminal state. */
  state = copy.states[1].next[2];
  assert(state > 0 && state <= copy.last_state);
  count = 0;
  for (att = copy.states[state].att; att != 0; att = copy.indexes[att].next) {
    assert(att > 0 && att <= copy.last_index);
    assert(copy.indexes[att].val >= 1 && copy.indexes[att].val <= DFA_INIT_SIZE);
    count++;
  }
  assert(count == DFA_INIT_SIZE);

  kill_dfa(&copy);
  kill_dfa(&dfa);
  dfa_end();
}

/* Regression test: dfa_finalize() used to decrement aux_count below zero
 * when fewer than ~6 strings had been added, indexing aux_dfa[] with a
 * negative remainder.
 */
static void
test_dfa_finalize_few_strings(void)
{
  dfa_t dfa;
  int state;

  dfa_init();
  new_dfa(&dfa, "few_strings");

  dfa_add_string(&dfa, "XO", 42, 0);
  dfa_finalize(&dfa);

  state = dfa.states[1].next[2];
  assert(state > 0 && state <= dfa.last_state);
  state = dfa.states[state].next[1];
  assert(state > 0 && state <= dfa.last_state);
  assert(dfa.states[state].att > 0);
  assert(dfa.indexes[dfa.states[state].att].val == 42);

  kill_dfa(&dfa);
  dfa_end();
}

int
main(void)
{
  test_copy_dfa_exact_max_states();
  test_copy_dfa_exact_max_indexes();
  test_dfa_finalize_few_strings();
  return 0;
}
