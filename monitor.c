/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   monitor.c                                          :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:16 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:37:20 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

/* Sets stop and prints the burnout (if any) under the same lock,
   so "burned out" is always the last line. burned_id 0 = no burnout. */
static void	end_simulation(t_sim *s, int burned_id)
{
	pthread_mutex_lock(&s->print_lock);
	if (burned_id)
		printf("%ld %d burned out\n", now_ms() - s->start, burned_id);
	s->stop = 1;
	pthread_mutex_unlock(&s->print_lock);
}

/* Returns 1 if coder c burned out. Sets *all_done to 0 if c needs
   more compiles. */
static int	check_coder(t_sim *s, t_coder *c, int *all_done)
{
	long	last;
	int		compiles;

	pthread_mutex_lock(&s->lock);
	last = c->last_compile;
	compiles = c->compiles;
	pthread_mutex_unlock(&s->lock);
	if (compiles < s->compiles_required)
		*all_done = 0;
	return (now_ms() - last > s->t_burnout);
}

void	*monitor_routine(void *arg)
{
	t_sim	*s;
	int		i;
	int		all_done;

	s = (t_sim *)arg;
	while (1)
	{
		all_done = 1;
		i = -1;
		while (++i < s->n)
		{
			if (check_coder(s, &s->coders[i], &all_done))
			{
				end_simulation(s, s->coders[i].id);
				return (NULL);
			}
		}
		if (all_done)
		{
			end_simulation(s, 0);
			return (NULL);
		}
		usleep(500);
	}
}
