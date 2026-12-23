import type { PageServerLoad } from './$types';
import { error, redirect } from '@sveltejs/kit';
import { randomBytes } from 'node:crypto';
import { PROJECT_ID_PATTERN, createProject } from '$lib/server/runner';
import { tutorialSteps } from '$lib/tutorial-steps';

export const load: PageServerLoad = async ({ cookies, params }) => {
    // 1. Handle Project ID (Session)
    // The id comes back from a cookie, which a visitor can edit: accept only ids of the
    // shape this page issues, and replace anything else with a fresh one.
    let projectId = cookies.get('project_id');
    if (!projectId || !PROJECT_ID_PATTERN.test(projectId)) {
        projectId = `user_project_${randomBytes(8).toString('hex')}`;
        cookies.set('project_id', projectId, { path: '/', maxAge: 60 * 60 * 24 * 30, sameSite: 'lax', httpOnly: true });
    }
    try {
        // creates it on a first visit, or again if it was cleared out for being unused
        await createProject(projectId);
    } catch (e: any) {
        console.error(`Failed to create project ${projectId}:`, e);
        throw error(500, 'Failed to initialize user project.');
    }

    // 2. Handle Step Data
    const stepId = parseInt(params.id, 10);
    const step = tutorialSteps.find(s => s.id === stepId);

    if (!step) {
        throw redirect(303, '/step/1');
    }

    return {
        projectId,
        step,
        totalSteps: tutorialSteps.length,
        // Titles only, for the table of contents
        steps: tutorialSteps.map(({ id, title }) => ({ id, title }))
    };
};
