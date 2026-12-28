// Saving and loading everything a machine is doing.
// Copyright (c) 2026 Stewart Dunn.
//
// Every field of the machine is here except what the host owns (loggers, breakpoints, the JIT) and
// caches, which start empty. A new field in the core has to be added here as well.
#include <algorithm>

#include "series7.h"
#include "machine_state.h"
#include "windermere.h"

#define FIELD(name) MachineState::field(archive, #name, name)

template <class Archive>
void EmuBase::archiveState(Archive &archive) {
  FIELD(passedCycles);
  FIELD(nextTickAt);
}

template <class Archive>
void ARM710::archiveState(Archive &archive) {
  FIELD(pendingIRQ);
  FIELD(pendingFIQ);
  FIELD(wfiRequested);
  FIELD(pageLoop_);
  FIELD(cfDiagEnabled);
  FIELD(series5HalFix);
  FIELD(netBookBlBankedSpFix_);
  FIELD(allExcIBit_);
  FIELD(nbExcTrace_);
  FIELD(insnCycleApprox);
  FIELD(series5HalStatusAddr);
  FIELD(series5HalShortCircuitWait);
  FIELD(series5ShadowNThread);
  FIELD(series5ShadowActive);
  FIELD(pcHistory);
  FIELD(pcHistoryIndex);
  FIELD(bank);
  FIELD(CPSR);
  FIELD(GPRs);
  FIELD(fiqBankedRegisters);
  FIELD(allModesBankedRegisters);
  FIELD(SPSRs);
  FIELD(cp15_id);
  FIELD(cp15_control);
  FIELD(cp15_translationTableBase);
  FIELD(cp15_domainAccessControl);
  FIELD(cp15_faultStatus);
  FIELD(cp15_faultAddress);
  FIELD(firstFaultCaptured_);
  FIELD(firstFaultPC_);
  FIELD(firstFaultFAR_);
  FIELD(firstFaultFSR_);
  FIELD(firstFaultDACR_);
  FIELD(faultLoopDetected_);
  FIELD(isTVersion);
  FIELD(nextTlbIndex);
  FIELD(faultTriggeredThisCycle);
  FIELD(prefetchCount);
  FIELD(prefetch);
  FIELD(prefetchFaults);
  FIELD(decodeFast_);
  FIELD(decodeCache_);
  FIELD(decodeCacheCheck_);
}

template <class Archive>
void VCFCard::archiveState(Archive &archive) {
  FIELD(ataCommandCount);
  FIELD(ataStatusReadCount);
  FIELD(sectorBoundaryCount);
  FIELD(image);
  FIELD(_inserted);
  FIELD(ccrOption);
  FIELD(ccrStatus);
  FIELD(ccrPin);
  FIELD(ccrCopy);
  FIELD(ataError);
  FIELD(ataFeatures);
  FIELD(ataSectorCount);
  FIELD(ataSectorNumber);
  FIELD(ataCylLow);
  FIELD(ataCylHigh);
  FIELD(ataDrive);
  FIELD(ataStatus);
  FIELD(sectorBuffer);
  FIELD(sectorBufferPos);
  FIELD(sectorBufferFill);
  FIELD(ataLBA);
  FIELD(ataSectorsRemaining);
  FIELD(ataWriting);
  FIELD(ataMultiSectorRead);
  FIELD(irqPending);
  FIELD(irqDelayCycles);
  FIELD(ataBusyReads);
  FIELD(faithfulMode_);
}

template <class Archive>
void NetworkCard::archiveState(Archive &archive) {
  FIELD(isIn_);
  FIELD(settings_);
  FIELD(registers_);
  FIELD(packets_);
  FIELD(isUsed_);
  FIELD(received_);
  FIELD(receivedCount_);
  FIELD(bank_);
  FIELD(packet_);
  FIELD(allocated_);
  FIELD(isWaitingToAllocate_);
  FIELD(latched_);
  FIELD(eventMask_);
  FIELD(pointer_);
}

template <class Archive>
void NetpadMmcCard::archiveState(Archive &archive) {
  FIELD(image_);
  FIELD(inserted_);
  FIELD(selected_);
  FIELD(phase_);
  FIELD(cmd_);
  FIELD(cmdLen_);
  FIELD(idleState_);
  FIELD(blockLen_);
  FIELD(out_);
  FIELD(outPos_);
  FIELD(readMultiple_);
  FIELD(writeMultiple_);
  FIELD(stopPending_);
  FIELD(nextBlock_);
  FIELD(writeBuf_);
  FIELD(writePos_);
  FIELD(writeBlock_);
}

template <class Archive>
void AudioCodecModel::archiveState(Archive &archive) {
  FIELD(buzzerClickHoldTicks);
  FIELD(buzzerClickHz);
  FIELD(codrReads);
  FIELD(codrWrites);
  FIELD(csintFiredCount);
  FIELD(dacQueue_);
  FIELD(adcQueue_);
  FIELD(dacHead_);
  FIELD(dacTail_);
  FIELD(adcHead_);
  FIELD(adcTail_);
  FIELD(adcFifoReadsSinceRefill_);
  FIELD(virtualTxFifoLevel_);
  FIELD(nextTxFifoDrainAt_);
  FIELD(codecCsintDeferredAt_);
  FIELD(hostSpeakerEnabled_);
  FIELD(hostMicEnabled_);
  FIELD(buzzerPhase_);
  FIELD(buzzerHoldTicks_);
  FIELD(cyclesPerAudioSample_);
  FIELD(codecCsintIntervalCycles_);
}

template <class Archive>
void Eiger::archiveState(Archive &archive) {
  FIELD(irqCauseCount);
  FIELD(regs_);
}

namespace SA1100 {

template <class Archive>
void Emulator::archiveUart(Archive &archive, UartState &uart) {
  MachineState::field(archive, "utcr0", uart.utcr0);
  MachineState::field(archive, "utcr1", uart.utcr1);
  MachineState::field(archive, "utcr2", uart.utcr2);
  MachineState::field(archive, "utcr3", uart.utcr3);
  MachineState::field(archive, "utsr0", uart.utsr0);
  MachineState::field(archive, "utsr1", uart.utsr1);
  MachineState::field(archive, "rxQueue", uart.rxQueue);
  MachineState::field(archive, "rxQueueHead", uart.rxQueueHead);
  MachineState::field(archive, "hostAttached", uart.hostAttached);
  MachineState::field(archive, "txQueue", uart.txQueue);
}

template <class Archive>
void Emulator::archiveState(Archive &archive, const uint8_t *rom, size_t romSize) {
  EmuBase::archiveState(archive);
  cpu.archiveState(archive);
  archive.changes("ROM", ROM, rom, std::min(romSize, sizeof(ROM)));
  FIELD(ramBanks_);
  uint8_t *const banks[] = {RAM, RAM2, RAM3, RAM4};
  for (int bank = 0; bank < ramBanks_; bank++) archive.bytes("RAM", banks[bank], kBankSize);
  eiger_->archiveState(archive);
  FIELD(s7CardInserted_);
  FIELD(s7PendingMedChgPulse_);
  FIELD(s7MedChgPulseAtCycle_);
  FIELD(cfIStateForceHoldUntil_);
  FIELD(nbCfSwapRemountPending_);
  FIELD(nbCfF32Drive_);
  FIELD(nbCfMediaClosePending_);
  FIELD(nbCfEjectedLevel_);
  FIELD(nbCfMcDumped_);
  FIELD(nbCfPwrDownPending_);
  FIELD(nbCfPwrCycleSocket_);
  FIELD(nbCfPwrUpAtCycle_);
  FIELD(s7CfDetectLevel_);
  FIELD(s7CfDetectFires_);
  FIELD(s7CfBootCard_);
  FIELD(s7CfEjectPending_);
  FIELD(s7CfMediaChangeCalled_);
  FIELD(s7CfForcePowerupDone_);
  FIELD(s7CfForceOpenmdDone_);
  FIELD(s7CfForceReopenDone_);
  FIELD(s7CfForceCreateDone_);
  FIELD(s7CfGenuinePwrupDone_);
  FIELD(s7CfMediaObj_);
  FIELD(s7CfRemountAtCycle_);
  FIELD(s7CfF32Drive_);
  FIELD(s7CfReattachRemount_);
  FIELD(s7CfInPlaceFlush_);
  FIELD(s7CfInPlaceOld_);
  FIELD(s7CfInPlaceNew_);
  FIELD(s7CfInPlaceFatOld_);
  FIELD(s7CfInPlaceFatNew_);
  FIELD(nbOsImageSectors_);
  cfCard.archiveState(archive);
  networkCard.archiveState(archive);
  FIELD(cardControl_);
  mmcCard.archiveState(archive);
  FIELD(cfIrqPrev_);
  FIELD(cfIrqLastCyc_);
  FIELD(cfIrqFiredCyc_);
  FIELD(cfBindObj_);
  FIELD(cfBindLastBoundary_);
  FIELD(cfBindStallCyc_);
  FIELD(cfBindKickCount_);
  FIELD(cfBindScanCyc_);
  FIELD(cfStallDiagCyc_);
  FIELD(cfBindLastDrainCyc_);
  FIELD(cfBindLastDrainBc_);
  FIELD(nbVtraceLo_);
  FIELD(nbVtraceHi_);
  FIELD(nbVtraceMax_);
  FIELD(nbVtraceCount_);
  FIELD(nbVtracePrevPc_);
  FIELD(configured);
  FIELD(flashAlias50_);
  FIELD(isNetpad_);
  FIELD(romWinMask_);
  FIELD(npAc97_);
  FIELD(npAc97Trace_);
  FIELD(npFpga_);
  FIELD(npMmcTrace_);
  FIELD(npContrast_);
  FIELD(npI2c_);
  FIELD(npSsp_);
  FIELD(npWakeAtCycle_);
  FIELD(npWakeReleaseAtCycle_);
  FIELD(npSleepPulseAtCycle_);
  FIELD(npAutoWakeDone_);
  FIELD(npKeysDown_);
  FIELD(npPcTrace_);
  FIELD(npLrWatch_);
  FIELD(npPcTraceLo_);
  FIELD(npPcTraceHi_);
  FIELD(npPcSeen_);
  archiveUart(archive, uart0);
  archiveUart(archive, uart1);
  archiveUart(archive, uart2);
  archiveUart(archive, uart3);
  archiveUart(archive, uart4);
  FIELD(kOsTimerScale);
  FIELD(osTimerScalePinned_);
  FIELD(osmr);
  FIELD(ossr);
  FIELD(oier);
  FIELD(ower);
  FIELD(osCrBase);
  FIELD(osCrBaseCycles);
  FIELD(matchAtCycle);
  FIELD(s7TickNextCycle_);
  FIELD(s7SyntheticOsmr1Active_);
  FIELD(s7ForcedReschedPending_);
  FIELD(s7ForcedReschedDeadline_);
  FIELD(s7CodecActiveUntil_);
  FIELD(s7Osmr1LastWriteCycle_);
  FIELD(s7Osmr1LastAckCycle_);
  FIELD(s7Osmr1AutoArmCount_);
  FIELD(s7Osmr2KickTicksLeft_);
  FIELD(s7Osmr2KickCount_);
  FIELD(s7Osmr1PeriodicArmCount_);
  FIELD(s7AfterHijackCount_);
  FIELD(s7EikonForceLoadAttempted_);
  FIELD(s7VideoForceLoadAttempted_);
  FIELD(nbCfLoadForceAttempted_);
  FIELD(nbFaithfulBootFired_);
  FIELD(nbFaithfulLastAtaCount_);
  FIELD(nbFaithfulLastAtaCycle_);
  FIELD(nbLoaderLastCallCyc_);
  FIELD(nbLoaderParkDumped_);
  FIELD(nbMedChgRefire_);
  FIELD(nbIrqSpFixed_);
  FIELD(nbBootMainUnblocked_);
  FIELD(nbHandler32Logged_);
  FIELD(nbEigerInitForced_);
  FIELD(nbByteTableFixed_);
  FIELD(eigerChunkMapped_);
  FIELD(osLoaderReachedFlag_);
  FIELD(nbPostAckTraceLeft_);
  FIELD(nbPccardInstallCalled_);
  FIELD(eigerTableDumped_);
  FIELD(eigerLateDumped_);
  FIELD(eigerChunkMappedCycle_);
  FIELD(osHandoffCycle_);
  FIELD(nbOsCfDispatchInstalled_);
  FIELD(nbReschedPokeArmed_);
  FIELD(nbReschedPokeNextCycle_);
  FIELD(nbPccardForceAttempted_);
  FIELD(nbUartFeedAttempted_);
  FIELD(nbWfiTraceCount_);
  FIELD(nbWfiWakeCount_);
  FIELD(nbFlushTraceCount_);
  FIELD(nbFlushSkipCount_);
  FIELD(nbFlushFixCount_);
  FIELD(nb80d8TraceCount_);
  FIELD(nbSleepHalted_);
  FIELD(nbSleepHaltCycle_);
  FIELD(nbSleepWakeCount_);
  FIELD(nbSleepWakePC_);
  FIELD(sscr0_);
  FIELD(sscr1_);
  FIELD(sspRxData_);
  FIELD(sspRxValid_);
  FIELD(sspRor_);
  FIELD(ucbGpioData_);
  FIELD(ucbGpioDir_);
  FIELD(ucbAudioCtrl0_);
  FIELD(ucbAudioCtrl1_);
  FIELD(ucbTelecomCtrl0_);
  FIELD(ucbTelecomCtrl1_);
  FIELD(ucbAdcNextIrqAt_);
  audio_.archiveState(archive);
  FIELD(s7SspRxEncoder_);
  FIELD(s7SspTxDecoder_);
  FIELD(mccr0_);
  FIELD(firstMcdr0WriteSinceMccr0_);
  FIELD(esdrvPcSeen_);
  FIELD(recordingDfcWaiting_);
  FIELD(recordChannelPtr_);
  FIELD(recBufPos_);
  FIELD(recBufFlips_);
  FIELD(recEsdrvStateSet_);
  FIELD(recEsdrvChannel_);
  FIELD(recTickCounter_);
  FIELD(sacLastRxSample_);
  FIELD(sacL2Redirected_);
  FIELD(sacr1ResetPolls_);
  FIELD(recNtimerFixed_);
  FIELD(recOpenPatched_);
  FIELD(recOwnerPA24_);
  FIELD(recNtimerHandle_);
  FIELD(recOwner_);
  FIELD(recAppTtb_);
  FIELD(recAppNT_);
  FIELD(recEdge_);
  FIELD(recDmaEng_);
  FIELD(recDmaIrq_);
  FIELD(recRateFix_);
  FIELD(recFaithful_);
  FIELD(recPlayTx_);
  FIELD(recDeliver_);
  FIELD(recDeliverLastCyc_);
  FIELD(recDeliverCount_);
  FIELD(recStoppedOnce_);
  FIELD(playActive_);
  FIELD(playLastDacCyc_);
  FIELD(playLastIrqCyc_);
  FIELD(recNetBookDefaultApplied_);
  FIELD(playbackClip_);
  FIELD(recWasCapturing_);
  FIELD(playBridgeActive_);
  FIELD(playBridgePos_);
  FIELD(playBridgeNextAt_);
  FIELD(playBridgeLastState_);
  FIELD(nbPlayActive_);
  FIELD(nbPlayOwnLast_);
  FIELD(nbPlayPos_);
  FIELD(nbPlayNextAt_);
  FIELD(nbPlayLastKernelTxCyc_);
  FIELD(nbPlayNoTx_);
  FIELD(nbPlayResolved_);
  FIELD(nbPlayFaithful_);
  FIELD(recEdgeBaseline_);
  FIELD(recEdgeBaselineSet_);
  FIELD(recEdgeSettleAt_);
  FIELD(recLastEdgeAssertCyc_);
  FIELD(recLastCodrSeen_);
  FIELD(recLastCodrAdvCyc_);
  FIELD(recStopCooldownUntil_);
  FIELD(recDmaEngChan_);
  FIELD(recDmaEngBaseline_);
  FIELD(recDmaEngBuffers_);
  FIELD(recDmaIrqBuffers_);
  FIELD(recSrcFeed_);
  FIELD(recPosValAddr_);
  FIELD(recRateStartCyc_);
  FIELD(recStopCountdown_);
  FIELD(sacStatusReads_);
  FIELD(sac7060Reads_);
  FIELD(sacBatchReads_);
  FIELD(dbgSadrReads_);
  FIELD(dbgSacsrReads_);
  FIELD(dbgS7SsdrTotal_);
  FIELD(dbgS7SsdrSilent_);
  FIELD(dbgIrqSspFires_);
  FIELD(dbgDeliverHookHits_);
  FIELD(dbgInjAttempt_);
  FIELD(dbgInjBlkMask_);
  FIELD(dbgInjBlkPend_);
  FIELD(dbgInjEval_);
  FIELD(dbgAudioTicks_);
  FIELD(sacTbsCounter_);
  FIELD(recSavedEf4_);
  FIELD(recSavedEf4ptr_);
  FIELD(esoundPcSeen_);
  FIELD(prevTickInEsdrv_);
  FIELD(prevTickInEsound_);
  FIELD(deferredKeyUps_);
  FIELD(lastKeyDownCycle_);
  FIELD(deferredPointerUp_);
  FIELD(lastTouchDownCycle_);
  FIELD(deferredPointerDown_);
  FIELD(kbdMatrix_);
  FIELD(kbdScanColumn_);
  FIELD(kbdScanColumnMask_);
  FIELD(kbdColumnDrive_);
  FIELD(rcnr);
  FIELD(rtar);
  FIELD(rttr);
  FIELD(rtsr);
  FIELD(rtcNextTickCycles);
  FIELD(rtcSecondsToSleep_);
  FIELD(rtcSlept_);
  FIELD(isNetBookRom_);
  FIELD(isSeries7Rom_);
  FIELD(isNetBookBootloader_);
  FIELD(s7OierWarnDone_);
  FIELD(s7DiagEtestSeen_);
  FIELD(s7DiagWservSeen_);
  FIELD(s7DiagShellSeen_);
  FIELD(s7DiagScDvSeen_);
  FIELD(s7DiagEFileSeen_);
  FIELD(s7DiagEikonSeen_);
  FIELD(s7TicksFired_);
  FIELD(s7InNTimerQTick_);
  FIELD(s7PostIrqHookInstalled_);
  FIELD(s7CsLockDecPending_);
  FIELD(s7DispatchLogged_);
  FIELD(s7VectorsProbed_);
  FIELD(s7DrainTriggerCount_);
  FIELD(s7DrainTriggerLastCycle_);
  FIELD(s7ForceSetCount_);
  FIELD(s7DfcPendingSetCount_);
  FIELD(s7LastIcprUnmasked_);
  FIELD(s7ForceReschedAllCount_);
  FIELD(s7ForceReschedAllLastCycle_);
  FIELD(s7DispatchBitInProgress_);
  FIELD(s7InstallLogged_);
  FIELD(s7EncoderLogged_);
  FIELD(s7CfEncoderLogged_);
  FIELD(traceWindowEnd_);
  FIELD(traceWindowStart_);
  FIELD(tracedPCs_);
  FIELD(prevMmuEnabled_);
  FIELD(gpio0Fired_);
  FIELD(gpio11NextCycle_);
  FIELD(penSampleNextCycle_);
  FIELD(penAtodFireAtCycle_);
  FIELD(nbTimer0NextCycle_);
  FIELD(pmcr);
  FIELD(pssr);
  FIELD(sleepActive_);
  FIELD(pspr);
  FIELD(pwer);
  FIELD(pcfr);
  FIELD(ppcr);
  FIELD(pgsr);
  FIELD(posr);
  FIELD(rsrr);
  FIELD(rcsr);
  FIELD(tucr);
  FIELD(gplr);
  FIELD(gpdr);
  FIELD(gpsr_latched);
  FIELD(grer);
  FIELD(gfer);
  FIELD(gedr);
  FIELD(gafr);
  FIELD(icmr);
  FIELD(iclr);
  FIELD(iccr);
  FIELD(icpr);
  FIELD(lccr0);
  FIELD(lccr1);
  FIELD(lccr2);
  FIELD(lccr3);
  FIELD(dbar1);
  FIELD(dcar1);
  FIELD(dbar2);
  FIELD(dcar2);
  FIELD(lcsr);
  FIELD(lcdFrameNextCycle_);
  FIELD(ppdr);
  FIELD(ppsr);
  FIELD(ppar);
  FIELD(psdr);
  FIELD(ppfr);
  FIELD(dmaCh_);
  FIELD(pwm_);
  FIELD(pwmBuzzerNextTickAt_);
  FIELD(pwmBuzzerToneHz_);
  FIELD(audioTickNextAt_);
  FIELD(s7RxRefillAt_);
  FIELD(hostClicks_);
  FIELD(s7ReschedClearedAtCycle_);
  FIELD(mdcnfg);
  FIELD(mdrefr);
  FIELD(msc0);
  FIELD(msc1);
  FIELD(msc2);
  FIELD(mecr);
  FIELD(smcnfg);
  FIELD(mdcas);
  FIELD(touchX);
  FIELD(touchY);
  FIELD(penDown);
  FIELD(unknownRegReads);
  FIELD(unknownRegWrites);
  FIELD(unmappedLogs);
  FIELD(asicReadLogs);
  FIELD(asicWriteLogs);
  FIELD(inputTrace_);
  FIELD(inputTraceReadsLeft_);
  FIELD(asicRegs);
  FIELD(asic40PollsBeforeReady);
  FIELD(asic40BusyUntilCycle_);
  FIELD(asic40MutexReleasePending_);
  FIELD(asic06PollsBeforeClear);
  FIELD(asic0aPollsBeforeClear);
  FIELD(eepromImage_);
  FIELD(machineIdOverridden_);
  FIELD(machineIdOverride_);
  FIELD(machineIdPrefixOffsets_);
  FIELD(machineIdPrefix_);
  FIELD(machineIdPrefixCardOffsets_);
  FIELD(nbOsPcHooksChecked_);
  FIELD(nbOsPcHooksOk_);
  FIELD(pcmciaReadLogs_);
  FIELD(pcmciaWriteLogs_);
  FIELD(irqCauseCount);
  FIELD(icmrPrev_);
  FIELD(lastRollingDumpCyc_);
}

size_t Emulator::stateSize(const uint8_t *rom, size_t romSize) {
  MachineState::Writer archive(nullptr);
  archiveState(archive, rom, romSize);
  return archive.size();
}

void Emulator::saveState(uint8_t *bytes, const uint8_t *rom, size_t romSize) {
  MachineState::Writer archive(bytes);
  archiveState(archive, rom, romSize);
}

bool Emulator::loadState(const uint8_t *bytes, size_t size, const uint8_t *rom, size_t romSize) {
  configure();  // Connects the parts to each other.
  MachineState::Reader archive(bytes, size);
  archiveState(archive, rom, romSize);
  cpu.flushTlb();
  cpu.onGuestCodeReplaced();
  return archive.isAtEnd();
}

}  // namespace SA1100

// The Series 5mx.

struct EtnaState {
  template <class Archive>
  static void archive(Archive &archive, Etna &etna) {
    MachineState::field(archive, "etna.prom", etna.prom);
    MachineState::field(archive, "etna.promChecksumLength", etna.promChecksumLength);
    MachineState::field(archive, "etna.promReadAddress", etna.promReadAddress);
    MachineState::field(archive, "etna.promReadValue", etna.promReadValue);
    MachineState::field(archive, "etna.promReadActive", etna.promReadActive);
    MachineState::field(archive, "etna.promAddressBitsReceived", etna.promAddressBitsReceived);
    MachineState::field(archive, "etna.promDataBitsSent", etna.promDataBitsSent);
    MachineState::field(archive, "etna.pendingInterrupts", etna.pendingInterrupts);
    MachineState::field(archive, "etna.interruptMask", etna.interruptMask);
    MachineState::field(archive, "etna.wake1", etna.wake1);
    MachineState::field(archive, "etna.wake2", etna.wake2);
    MachineState::field(archive, "etna.cardPresent", etna.cardPresent);
    MachineState::field(archive, "etna.pcCdIntStatus", etna.pcCdIntStatus);
    MachineState::field(archive, "etna.pcCdIntMask", etna.pcCdIntMask);
    MachineState::field(archive, "etna.sktCtrl", etna.sktCtrl);
    MachineState::field(archive, "etna.cfIreqWirePrev", etna.cfIreqWirePrev);
    MachineState::field(archive, "etna.sktVarB0", etna.sktVarB0);
    MachineState::field(archive, "etna.sktVarB1", etna.sktVarB1);
    MachineState::field(archive, "etna.socketReadLogs", etna.socketReadLogs);
    MachineState::field(archive, "etna.pcCdIntStatusLogs", etna.pcCdIntStatusLogs);
    MachineState::field(archive, "etna.rdyPollsUntilReady", etna.rdyPollsUntilReady);
    MachineState::field(archive, "etna.intClearBit0Count", etna.intClearBit0Count);
  }
};

namespace {
template <class Archive>
void archiveTimer(Archive &archive, Timer &timer) {
  MachineState::field(archive, "timer.nextTickAt", timer.nextTickAt);
  MachineState::field(archive, "timer.config", timer.config);
  MachineState::field(archive, "timer.interval", timer.interval);
  MachineState::field(archive, "timer.value", timer.value);
}

template <class Archive>
void archiveUart(Archive &archive, UART &uart) {
  MachineState::field(archive, "uart.portControl", uart.portControl);
  MachineState::field(archive, "uart.frameControl", uart.frameControl);
  MachineState::field(archive, "uart.interrupts", uart.interrupts);
  MachineState::field(archive, "uart.interruptMask", uart.interruptMask);
  MachineState::field(archive, "uart.hostAttached", uart.hostAttached);
  MachineState::field(archive, "uart.rxFifo", uart.rxFifo);
  MachineState::field(archive, "uart.txQueue", uart.txQueue);
}
}  // namespace

namespace Windermere {

template <class Archive>
void Emulator::archiveState(Archive &archive, const uint8_t *rom, size_t romSize) {
  EmuBase::archiveState(archive);
  cpu.archiveState(archive);
  archive.changes("ROM", ROM, rom, std::min(romSize, sizeof(ROM)));
  archive.bytes("MemoryBlockC0", MemoryBlockC0, sizeof(MemoryBlockC0));
  archive.bytes("MemoryBlockD0", MemoryBlockD0, sizeof(MemoryBlockD0));
  archiveTimer(archive, tc1);
  archiveTimer(archive, tc2);
  archiveUart(archive, uart1);
  archiveUart(archive, uart2);
  EtnaState::archive(archive, etna);
  cfCard.archiveState(archive);
  audio.archiveState(archive);
  FIELD(scratchRegs);
  FIELD(romNameStride);
  FIELD(romHasLocales);
  FIELD(languageEntry);
  FIELD(variant_);
  FIELD(pendingInterrupts);
  FIELD(interruptMask);
  FIELD(portValues);
  FIELD(portDirections);
  FIELD(pwrsr);
  FIELD(lcdControl);
  FIELD(lcdAddress);
  FIELD(rtc);
  FIELD(rtcSecondsToSleep_);
  FIELD(rtcSlept_);
  FIELD(lastSSIRequest);
  FIELD(ssiReadCounter);
  FIELD(kScan);
  FIELD(keyboardColumns);
  FIELD(touchX);
  FIELD(touchY);
  FIELD(penDown);
  FIELD(penUpLatched);
  FIELD(penSamplesSinceDown);
  FIELD(penLatchDeadline);
  FIELD(doorOpen);
  FIELD(machineIdPrefixOffsets);
  FIELD(machineIdPrefix);
  FIELD(machineIdPrefixCardOffsets);
  FIELD(cfProbeLogs);
  FIELD(cfIntLogs);
  FIELD(mcintPrev);
  FIELD(mcintTransitionLogs);
  FIELD(cfIrqPrev);
  FIELD(cfIrqTransitionLogs);
  FIELD(fiqDeliveryLogs);
  FIELD(fiqDeliveryCount);
  FIELD(fiqCauseCount);
  FIELD(irqCauseCount);
  FIELD(irqDeliveryCount);
  FIELD(eint3DispatchLogs);
  FIELD(intMaskLogs);
  FIELD(halted);
  FIELD(asleep);
  FIELD(mcintEdgePending);
  FIELD(cfIrqLine);
  FIELD(cfReenableMode);
  FIELD(cfReenableDelayCyc);
  FIELD(cfLevelArmed);
  FIELD(cfDfcCleanupSeen);
  FIELD(cfIdleSinceCyc);
  FIELD(cfMode10ReenableCount);
  FIELD(cfMode11CallCount);
  FIELD(cfMode11NextAllowedCyc);
  FIELD(cfMode12ReenableCount);
  FIELD(cfMode12NextAllowedCyc);
  FIELD(cfDfcDriverPtr);
  FIELD(cfDfcCardIreqFn);
  FIELD(cfDfcTimerFn);
  FIELD(cfMode12DfcInvocations);
  FIELD(cfMode12DfcNextAllowedCyc);
  FIELD(cfDfcLiveDriverPtr);
  FIELD(prevIntClearCount);
  FIELD(prevAtaStatusReads);
  FIELD(cfStatIrqAssertions);
  FIELD(cfStatIrqDeassertions);
  FIELD(cfStatEint3Dispatches);
  FIELD(cfStatReschedulePokes);
  FIELD(cfDiagEnabled);
  FIELD(cfDiagCyclesRemaining);
  FIELD(cfReschedulePokeEnabled);
  FIELD(cfFastWatchdog);
  FIELD(cfFastWatchdogHits);
  FIELD(cfFastWatchdogLogs);
  FIELD(cfAccelTimer);
  FIELD(cfAccelTimerHits);
  FIELD(cfRomCallbackAddr);
  FIELD(cfRomTrampolinePC);
  FIELD(cfDirectInvoke);
  FIELD(cfDirectInvokeThis);
  FIELD(cfDirectInvokeLastCyc);
  FIELD(cfDirectInvokeHits);
  FIELD(cfStuckSinceCycles);
  FIELD(cfNextPokeAllowedAt);
  FIELD(cfLastDrainCountAtCheck);
  FIELD(cfLastDrainProgressCycles);
  FIELD(codecConfig);
  FIELD(codecLeftGain);
  FIELD(codecEnabled);
  FIELD(audioAmpEnabled);
  FIELD(dacHistory);
  FIELD(dacHistoryHead);
  FIELD(dacHistoryCount);
  FIELD(buzzerCtrl);
  FIELD(recordChannelPtr);
  FIELD(bootloaderPseudoDfc);
  FIELD(sawBootloaderPseudoDfc);
  FIELD(codecOnAtCycles);
  FIELD(recordingCodrBaseline);
  FIELD(dfcThunkInstalled);
  FIELD(codecIntLoggedOnce);
  FIELD(audioRegisterHandlingEnabled);
}

size_t Emulator::stateSize(const uint8_t *rom, size_t romSize) {
  MachineState::Writer archive(nullptr);
  archiveState(archive, rom, romSize);
  return archive.size();
}

void Emulator::saveState(uint8_t *bytes, const uint8_t *rom, size_t romSize) {
  MachineState::Writer archive(bytes);
  archiveState(archive, rom, romSize);
}

bool Emulator::loadState(const uint8_t *bytes, size_t size, const uint8_t *rom, size_t romSize) {
  configure();  // Connects the parts to each other.
  MachineState::Reader archive(bytes, size);
  archiveState(archive, rom, romSize);
  cpu.flushTlb();
  cpu.onGuestCodeReplaced();
  return archive.isAtEnd();
}

}  // namespace Windermere
