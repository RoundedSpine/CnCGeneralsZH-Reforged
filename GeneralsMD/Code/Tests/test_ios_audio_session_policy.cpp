/*
 * The iOS audio session's permission arithmetic (Platform/IOSAudioSessionPolicy.h): the epoch and
 * bit layout that decides whether the recovery worker may start or resume the device. A cold start
 * must already be granted, because the worker's first Healthy pass stops a running device that
 * cannot resume.
 */
#include "test_harness.h"

#include "Platform/IOSAudioSessionPolicy.h"

using namespace IOSAudioSessionPolicy;

TEST(a_cold_start_grants_resume_permission)
{
	const unsigned long long epoch = nextEpoch(0);
	CHECK(epoch == 4);
	const unsigned long long permission = watchingPermission(epoch);
	CHECK((permission & RESUME) != 0);
	CHECK(canResume(true, permission, true));
	CHECK(!canResume(false, permission, true));
	CHECK(!canResume(true, permission, false));
}

TEST(a_new_watch_advances_the_epoch_and_clears_the_grant)
{
	const unsigned long long permission = watchingPermission(4);
	const unsigned long long epoch = nextEpoch(permission);
	CHECK(epoch == 8);
	CHECK((epoch & RESUME) == 0);
	CHECK(!canResume(true, epoch, true));
	CHECK(sameEpoch(epoch | 2, epoch));
	CHECK(!sameEpoch(epoch | 2, epoch - 4));
}

TEST(only_an_ended_interruption_that_should_resume_grants_permission)
{
	const unsigned long long epoch = 12;
	CHECK(interruptionPermission(epoch, true, true) == epoch);	// a begin never grants
	CHECK(interruptionPermission(epoch, false, true) == (epoch | RESUME));
	CHECK(interruptionPermission(epoch, false, false) == epoch);
	CHECK(interruptionStatus(epoch, true, true) == (epoch | INTERRUPTED));
	CHECK(interruptionStatus(epoch, false, false) == (epoch | ENDED_WITHOUT_RESUME));
	CHECK(interruptionStatus(epoch, false, true) == epoch);
}

TEST(media_service_changes_keep_the_epoch_and_only_reset_may_restore_permission)
{
	const unsigned long long epoch = 16;
	CHECK(mediaServicesLost(epoch) == epoch);
	CHECK(!canResume(true, mediaServicesLost(epoch), true));
	CHECK(mediaServicesResetAllowsResume(epoch, epoch));
	CHECK(!mediaServicesResetAllowsResume(epoch, epoch | INTERRUPTED));
	CHECK(!mediaServicesResetAllowsResume(epoch, epoch | ENDED_WITHOUT_RESUME));
	CHECK(mediaServicesResetPermission(epoch, true) == (epoch | RESUME));
	CHECK(mediaServicesResetPermission(epoch, false) == epoch);
}
