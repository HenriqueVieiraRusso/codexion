/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.c                                             :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: hevieira <hevieira@student.42.fr>          +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/09 13:24:11 by hevieira          #+#    #+#             */
/*   Updated: 2026/12/09 13:37:22 by hevieira         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "codexion.h"

int	main(int argc, char **argv)
{
	t_sim	s;
	int		i;

	if (parse_args(&s, argc, argv) || init_sim(&s))
	{
		fprintf(stderr, "Error: invalid arguments\n");
		return (1);
	}
	i = -1;
	while (++i < s.n)
		pthread_create(&s.coders[i].thread, NULL, coder_routine,
			&s.coders[i]);
	pthread_create(&s.monitor, NULL, monitor_routine, &s);
	i = -1;
	while (++i < s.n)
		pthread_join(s.coders[i].thread, NULL);
	pthread_join(s.monitor, NULL);
	pthread_mutex_destroy(&s.lock);
	pthread_mutex_destroy(&s.print_lock);
	free(s.coders);
	free(s.dongles);
	return (0);
}
