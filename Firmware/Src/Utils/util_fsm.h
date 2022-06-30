/*********************************************************************
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/

#pragma once

#include <stdint.h>

#include "util_ao.h"
#include "util_debug.h"
#include "util_rtos.h"

#include "app_msa.h"
#include "app_debug.h"

#define MSM_VALID 1

namespace utils {
namespace cfpmsa {
namespace fsm {

enum module_state {
    ms_Reset,
    ms_Initialize,
    ms_LowPower,
    ms_HighPowerUp,
    ms_TxOff,
    ms_TxTurnOn,
    ms_Ready,
    ms_TxTurnOff,
    ms_HighPowerDown,
    ms_Fault,
    ms_NoFault
};

class IState;
class IFSM {
  public:
    virtual IState *current_state() = 0;
    virtual IState *last_state() = 0;
    // virtual void to_state(IState *, bool force = false) = 0;
    virtual void to_state(IState *, bool force = false, bool skip_enter = false) = 0;
};

class IState {
  public:
    IState(IFSM *fsmp) : fsmp_{fsmp} {}

    virtual void enter(void) = 0;
    virtual void exit(void) = 0;
    virtual void process_events(uint32_t events) = 0;

  protected:
    IFSM *fsmp_;
};

class State_Reset : public IState {
  public:
    State_Reset(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_Initialize : public IState {
  public:
    State_Initialize(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_LowPower : public IState {
  public:
    State_LowPower(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_HighPowerUp : public IState {
  public:
    State_HighPowerUp(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_TxOff : public IState {
  public:
    State_TxOff(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_TxTurnOn : public IState {
  public:
    State_TxTurnOn(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_Ready : public IState {
  public:
    State_Ready(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_TxTurnOff : public IState {
  public:
    State_TxTurnOff(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_HighPowerDown : public IState {
  public:
    State_HighPowerDown(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};
class State_Fault : public IState {
  public:
    State_Fault(IFSM *fsm) : IState{fsm} {}
    void enter(void) override;
    void exit(void) override;
    void process_events(uint32_t events) override;
    uint64_t _enter_time;
};

extern State_Reset state_Reset;
extern State_Initialize state_Initialize;
extern State_LowPower state_LowPower;
extern State_HighPowerUp state_HighPowerUp;
extern State_TxOff state_TxOff;
extern State_TxTurnOn state_TxTurnOn;
extern State_Ready state_Ready;
extern State_TxTurnOff state_TxTurnOff;
extern State_HighPowerDown state_HighPowerDown;
extern State_Fault state_Fault;

class FSM : public utils::ActiveObject, public IFSM {
  public:
    static const uint32_t MOD_RSTs_Deasserted = 0x00000001UL;
    static const uint32_t MOD_RSTs_Asserted = 0x00000002UL;
    static const uint32_t MOD_LOPWRs_Deasserted = 0x00000004UL;
    static const uint32_t MOD_LOPWRs_Asserted = 0x00000008UL;
    static const uint32_t TX_DISs_Deasserted = 0x00000010UL;
    static const uint32_t TX_DISs_Asserted = 0x00000020UL;
    static const uint32_t Fault_Conditions = 0x00000040UL;
    static const uint32_t Soft_MOD_LOPWRs_Deasserted = 0x00000080UL;
    static const uint32_t Soft_TX_DISs_Deasserted = 0x00000100UL;
    static const uint32_t Soft_MOD_LOPWRs_Asserted = 0x00000200UL;
    static const uint32_t Soft_TX_DISs_Asserted = 0x00000400UL;
    static const uint32_t BREATH_TRIGGER = 0x00000800UL;
    static const uint32_t ALL_FLAGS = 0x0000001FFUL;

    FSM();
    ~FSM() = default;

    inline __attribute__((always_inline)) uint32_t post_event(uint32_t flags) {
        return _mq.put(&flags, 0, 0);
    }

    inline __attribute__((always_inline)) uint32_t post_event_wait(uint32_t flags, uint32_t timeout) {
        return _mq.put(&flags, 0, timeout);
    }
    uint32_t breath_trigger(void) { 
        return post_event(BREATH_TRIGGER); 
    }
    uint16_t breath_ticks(void) { return _breath_ticks; }
    
    IState *current_state(void) override;
    IState *last_state(void) override;

    // void to_state(IState *, bool force = false) override;
    void to_state(IState *, bool force = false, bool skip_enter = false) override;

    bool is_LowPwrOrBelow(void) {
        return (nullptr != state_ &&
                (((IState *)&state_LowPower == state_) ||
                 ((IState *)&state_Reset == state_) ||
                 ((IState *)&state_Initialize == state_)));
    }

    bool is_LowPwr(void) {
        return (nullptr != state_ && (IState *)&state_LowPower == state_);
    }

    bool is_HighPowerUp(void) {
        return (nullptr != state_ && (IState *)&state_HighPowerUp == state_);
    }

    bool is_HighPowerDown(void) {
        return (nullptr != state_ && (IState *)&state_HighPowerDown == state_);
    }

    bool is_TxOff(void) {
        return (nullptr != state_ && (IState *)&state_TxOff == state_);
    }

    bool is_TxTurnOn(void) {
        return (nullptr != state_ && (IState *)&state_TxTurnOn == state_);
    }

    bool is_TxTurnOff(void) {
        return (nullptr != state_ && (IState *)&state_TxTurnOff == state_);
    }

    bool is_Ready(void) {
        return (nullptr != state_ && (IState *)&state_Ready == state_);
        // return sys_msa.msm_cur_state == utils::cfpmsa::fsm::module_state::ms_Ready;
    }

    bool is_Fault(void) {
        return (nullptr != state_ && (IState *)&state_Fault == state_);
    }

    inline bool is_Steady(void) {
      return is_LowPwr() || is_TxOff() || is_Ready();
    }

    inline bool is_Transient(void) {
      return !is_Steady();
    }

    bool is_txOffOrAbove(void) {
        return (nullptr != state_ &&
                (is_TxOff() ||
                 is_TxTurnOn() ||
                 is_Ready() ||
                 is_TxTurnOff()));
    }

    inline bool is_Ready_MSA(void) {
        return app::msa::MSA::internal_read(0xB016) == 0x20;
    }

    inline bool is_TxTurnOn_MSA(void) {
        return app::msa::MSA::internal_read(0xB016) == (1 << 4);
    }

    inline bool is_TxTurnOff_MSA(void) {
        return app::msa::MSA::internal_read(0xB016) == (1 << 7);
    }

    inline bool is_TxTurnOnOrAbove_MSA(void) {
        return is_TxTurnOn_MSA() || is_TxTurnOff_MSA() || is_Ready_MSA();
    }

    inline bool is_faws_type_A_state(void) {
      return (is_LowPwr() ||
              is_HighPowerUp() ||
              is_TxOff() ||
              is_TxTurnOn() ||
              is_Ready() ||
              is_TxTurnOff()||
              is_HighPowerDown()||
              is_Fault());
    }

    inline bool is_faws_type_B_state(void) {
      return (is_TxOff() ||
              is_TxTurnOn() ||
              is_Ready() ||
              is_TxTurnOff()||
              is_Fault());
    }

    inline bool is_faws_type_C_state(void) {
      return (is_Ready()||
              is_Fault());
    }
    // bool is_LowPwrFromInitialize(void) {
    //   return is_LowPwr() && (nullptr != last_state_ && (IState *)&state_Initialize == last_state_);
    // }

    inline __attribute__((always_inline)) void point(uint16_t point) {
        sys_msa.internal_write(app::msa::FSM_POINT_ADDR, point);
    }
    inline __attribute__((always_inline)) uint16_t point(void){
        // return sys_msa.internal_read_sub(app::msa::FSM_POINT_ADDR, app::msa::MSA::REG_TYPE::VENDOR_0xD800);
        return sys_msa.internal_read(app::msa::FSM_POINT_ADDR);
    }

 	void goto_fault(uint16_t err_code = 0);
  bool fast_lowpwr_flag;

  private:
    void process_events(uint32_t events);

    IState *state_;
    IState *last_state_;
    void spin(void);
    utils::rtos::message_queue _mq;
    static constexpr int FSM_STACKSIZE = 20 * 256; //20*256
    uint16_t _breath_ticks = 0;
};

} // namespace fsm
} // namespace cfpmsa
} // namespace utils

extern utils::cfpmsa::fsm::FSM task_fsm;
