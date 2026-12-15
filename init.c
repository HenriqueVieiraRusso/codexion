/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   init.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:07 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 18:13:43 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Returns the number, or -1 if s is not a positive integer <= INT_MAX. */
static long	parse_num(char *s)
{
	long	n;
	int		i;

	n = 0;
	i = 0;
	if (s[0] == '\0')
		return (-1);
	while (s[i])
	{
		if (s[i] < '0' || s[i] > '9' || n > 2147483647)
			return (-1);
		n = n * 10 + (s[i] - '0');
		i++;
	}
	if (n > 2147483647)
		return (-1);
	return (n);
}

int	parse_args(t_sim *s, int argc, char **argv)
{
	long	v[7];
	int		i;

	if (argc != 9)
		return (1);
	i = -1;
	while (++i < 7)
	{
		v[i] = parse_num(argv[i + 1]);
		if (v[i] < 0)
			return (1);
	}
	if (v[0] < 1 || v[5] < 1)
		return (1);
	if (strcmp(argv[8], "fifo") != 0 && strcmp(argv[8], "edf") != 0)
		return (1);
	s->n = v[0];
	s->t_burnout = v[1];
	s->t_compile = v[2];
	s->t_debug = v[3];
	s->t_refactor = v[4];
	s->compiles_required = v[5];
	s->cooldown = v[6];
	s->edf = (strcmp(argv[8], "edf") == 0);
	return (0);
}

/* Coder i sits between dongle i and dongle i + 1
   (the last coder wraps around to dongle 0). */
static void	init_coder(t_sim *s, int i)
{
	t_coder	*c;

	c = &s->coders[i];
	c->id = i + 1;
	c->sim = s;
	c->last_compile = s->start;
	c->compiles = 0;
	c->first = &s->dongles[i];
	c->second = &s->dongles[(i + 1) % s->n];
}

int	init_sim(t_sim *s)
{
	int	i;

	s->coders = malloc(sizeof(t_coder) * s->n);
	s->dongles = malloc(sizeof(t_dongle) * s->n);
	if (!s->coders || !s->dongles)
	{
		free(s->coders);
		free(s->dongles);
		return (1);
	}
	memset(s->dongles, 0, sizeof(t_dongle) * s->n);
	s->stop = 0;
	s->tickets = 0;
	s->start = now_ms() + 50;
	pthread_mutex_init(&s->lock, NULL);
	pthread_mutex_init(&s->print_lock, NULL);
	i = 0;
	while (i < s->n)
	{
		init_coder(s, i);
		i++;
	}
	return (0);
}
