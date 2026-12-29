import unittest
from unittest.mock import Mock, patch

from select_build import select, select_pr


class SelectBuildTests(unittest.TestCase):
    def setUp(self):
        self.run = dict(
            id=123,
            run_number=1,
            head_sha="abc",
            head_branch="main",
            event="push",
            head_repository={"full_name": "org/project"},
            status="completed",
            conclusion="success",
        )
        self.runs = {"workflow_runs": [self.run]}
        self.empty = {"workflow_runs": []}
        self.bundle = {"artifacts": [dict(name="release-bundle", expired=False)]}
        self.sleep = Mock()

    def choose(self, *responses):
        self.get = Mock(side_effect=responses)
        return select("org/project", "abc", self.get, self.sleep, attempts=2)

    def test_exact_run(self):
        self.assertEqual(self.choose(self.runs, self.bundle), 123)
        self.assertIn("/runs/123/artifacts", self.get.call_args.args[0])
        self.sleep.assert_not_called()

    def test_untrusted_or_unrelated(self):
        runs = [
            dict(self.run, **change)
            for change in (
                dict(head_sha="other"),
                dict(head_branch="feature"),
                dict(event="pull_request"),
                dict(event="workflow_dispatch"),
                dict(head_repository={"full_name": "fork/project"}),
            )
        ]
        self.assertIsNone(self.choose({"workflow_runs": runs}, {"workflow_runs": runs}))

    def test_missing_expired_or_incomplete(self):
        self.assertIsNone(self.choose(self.empty, self.empty))
        for artifacts in (
            [],
            [dict(name="release-bundle", expired=True)],
            [dict(name="windows-x64", expired=False)],
        ):
            self.assertIsNone(self.choose(self.runs, {"artifacts": artifacts}))

    def test_wait_for_push(self):
        pending = {"workflow_runs": [dict(self.run, status="in_progress", conclusion=None)]}
        for first in (self.empty, pending):
            self.assertEqual(self.choose(first, self.runs, self.bundle), 123)
        with self.assertRaises(TimeoutError):
            self.choose(pending, pending)

    def test_latest_push_failure_blocks_old_success(self):
        for conclusion in ("failure", "cancelled"):
            latest = dict(self.run, id=456, run_number=2, conclusion=conclusion)
            for runs in ([latest, self.run], [self.run, latest]):
                with self.assertRaises(RuntimeError):
                    self.choose({"workflow_runs": runs}, self.bundle)
                self.assertEqual(self.get.call_count, 1)

    def test_latest_push_pending_then_success(self):
        latest = dict(self.run, id=456, run_number=2)
        pending = dict(latest, status="in_progress", conclusion=None)
        self.assertEqual(
            self.choose(
                {"workflow_runs": [pending, self.run]}, {"workflow_runs": [self.run, latest]}, self.bundle
            ),
            456,
        )
        self.sleep.assert_called_once()
        self.assertIn("/runs/456/artifacts", self.get.call_args.args[0])

    def test_fail_closed(self):
        for conclusion in ("failure", "cancelled"):
            with self.assertRaises(RuntimeError):
                self.choose({"workflow_runs": [dict(self.run, conclusion=conclusion)]})
        with self.assertRaises(OSError):
            self.choose(self.runs, OSError("GitHub API unavailable"))


class PullRequestTests(unittest.TestCase):
    def setUp(self):
        self.pr = dict(
            number=7,
            merged_at="today",
            merge_commit_sha="merged",
            head=dict(sha="head", repo=dict(full_name="owner/project")),
            base=dict(ref="main"),
            user=dict(login="owner"),
        )
        self.run = dict(
            id=555,
            status="completed",
            conclusion="success",
            event="pull_request",
            head_sha="head",
            actor=dict(login="owner"),
            triggering_actor=dict(login="owner"),
            head_repository=dict(full_name="owner/project"),
        )

    def choose(self, tree="same", expired=False):
        get = Mock(
            side_effect=[
                [self.pr],
                {"workflow_runs": [self.run]},
                {"artifacts": [dict(name="pr-7-same", expired=expired)]},
            ]
        )
        return select_pr("owner/project", "merged", tree, get)

    def test_merge_or_squash_matching_tree(self):
        self.assertEqual(self.choose(), (555, "pr-7-same"))

    def test_different_tree_or_unavailable_bundle(self):
        self.assertIsNone(self.choose(tree="changed"))
        self.assertIsNone(self.choose(expired=True))
        self.pr["number"] = 8
        self.assertIsNone(self.choose())

    def test_wrong_merge_or_fork(self):
        for change in (
            dict(merged_at=None),
            dict(merge_commit_sha="other"),
            dict(user=dict(login="someone")),
            dict(base=dict(ref="other")),
            dict(head=dict(sha="head", repo=dict(full_name="other/fork"))),
        ):
            with self.subTest(change=change):
                with patch.dict(self.pr, change):
                    self.assertIsNone(self.choose())

    def test_failed_or_stale_run(self):
        for change in (
            dict(head_sha="stale"),
            dict(event="push"),
            dict(conclusion="failure"),
            dict(status="in_progress"),
            dict(triggering_actor=dict(login="other")),
            dict(actor=dict(login="other")),
            dict(head_repository=None),
        ):
            with self.subTest(change=change):
                with patch.dict(self.run, change):
                    self.assertIsNone(self.choose())
