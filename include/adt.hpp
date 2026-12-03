/*
 * SPDX-FileCopyrightText: 2026 recelilious and the Paneport contributors
 * SPDX-License-Identifier: LGPL-2.1-or-later
 */

/* Two helpers for std::variant, written for the uses in src/airconv. They replace a header whose
 * text came from an answer under CC BY-SA 4.0 (C-0003 in the Paneport repository). */

#pragma once

#include <utility>
#include <variant>

namespace dxmt::variants {

/* Never called: its result type names the alternatives of both variants, first those of the
 * left one, in their order. The parameters are pointers so that the variants stay unused. */
template <typename... Left, typename... Right>
std::variant<Left..., Right...>
join(std::variant<Left...> *, std::variant<Right...> *);

} // namespace dxmt::variants

/* The variant that can hold whatever Left or Right can hold. */
template <typename Left, typename Right>
using template_concat_t =
  decltype(dxmt::variants::join(std::declval<Left *>(), std::declval<Right *>()));

/* One visitor made of several callables, for std::visit: each alternative goes to the callable
 * whose parameter fits it best. */
template <typename... Callables> struct patterns : Callables... {
  using Callables::operator()...;
};

template <typename... Callables>
patterns(Callables...) -> patterns<Callables...>;
